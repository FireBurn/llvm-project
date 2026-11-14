//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The kernel has no SIGEV_THREAD, so timer_create gives such a timer a thread
/// of its own and makes the kernel timer SIGEV_THREAD_ID towards it. The
/// thread waits for the signal and calls the function. The timer keeps the
/// kernel's id as its timer_t; the threads are found again by that id.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_TIME_LINUX_SIGEV_THREAD_H
#define LLVM_LIBC_SRC_TIME_LINUX_SIGEV_THREAD_H

#include "hdr/errno_macros.h"
#include "hdr/pthread_macros.h"
#include "hdr/signal_macros.h"
#include "hdr/types/clockid_t.h"
#include "hdr/types/pid_t.h"
#include "hdr/types/pthread_attr_t.h"
#include "hdr/types/pthread_t.h"
#include "hdr/types/siginfo_t.h"
#include "hdr/types/sigset_t.h"
#include "hdr/types/struct___pthread_cleanup_frame.h"
#include "hdr/types/struct_sigevent.h"
#include "hdr/types/timer_t.h"
#include "src/__support/CPP/atomic.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getpid.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/rt_sigprocmask.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/rt_sigtimedwait.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/tgkill.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/timer_create.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/identifier.h"
#include "src/__support/threads/linux/futex_utils.h"
#include "src/__support/threads/raw_mutex.h"
#include "src/__support/threads/thread.h"
#include "src/pthread/create_thread.h"
#include "src/pthread/pthread_default_attr.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
namespace sigev_thread {

// The signal of these timers. It is the library's, as CANCEL_SIGNAL is: no
// thread but a timer's own waits for it. The two do not meet, as a timer's
// thread has the signal blocked, except while the function has changed the
// mask.
constexpr int TIMER_SIGNAL = 32;

enum : FutexWordType { WAITING = 0, GO = 1, FAILED = 2 };

// The record of a timer lives on the stack of its thread, which takes it out of
// the registry before it ends. That is when the timer is deleted, or when the
// function calls pthread_exit, after which the timer runs nothing more.
struct Timer {
  Timer *next;
  int kernel_id;
  void (*function)(sigval);
  sigval value;
  pid_t tid;
  Futex start{WAITING};
  cpp::Atomic<bool> deleted = false;
};

// What timer_create gives a new thread, on the stack of timer_create, which
// waits until the thread has handed back its Timer.
struct Handoff {
  void (*function)(sigval);
  sigval value;
  Futex ready{0};
  Timer *timer;
};

LIBC_INLINE_VAR RawMutex registry_lock;
LIBC_INLINE_VAR Timer *registry = nullptr;

// Takes the timer out of the registry, if it is still there.
LIBC_INLINE void unregister(void *arg) {
  registry_lock.lock();
  for (Timer **link = &registry; *link != nullptr; link = &(*link)->next) {
    if (*link == arg) {
      *link = (*link)->next;
      break;
    }
  }
  (void)registry_lock.unlock();
}

LIBC_INLINE void *thread_main(void *arg) {
  Handoff *handoff = static_cast<Handoff *>(arg);
  Timer self;
  self.next = nullptr;
  self.kernel_id = -1;
  self.function = handoff->function;
  self.value = handoff->value;
  self.tid = internal::gettid();
  self.start.store(WAITING);
  handoff->timer = &self;
  handoff->ready.store(1);
  handoff->ready.notify_one();

  // The parent is still making the kernel timer. If that fails there is
  // nothing for this thread to do.
  while (self.start.load() == WAITING)
    (void)self.start.wait(WAITING);
  if (self.start.load() == FAILED)
    return nullptr;

  // Runs if the function ends the thread.
  __pthread_cleanup_frame cleanup = {unregister, &self, nullptr};
  current_thread().attrib->cleanup_stack.push(&cleanup);

  sigset_t set = signals::empty_set();
  signals::add(set, TIMER_SIGNAL);
  for (;;) {
    siginfo_t info{};
    if (!linux_syscalls::rt_sigtimedwait(&set, &info, nullptr))
      continue;
    if (info.si_code == SI_TIMER) {
      // timer_delete may already have run: nothing may be called after it.
      if (!self.deleted.load(cpp::MemoryOrder::ACQUIRE))
        self.function(self.value);
      // The function may have changed the signal mask of the thread.
      (void)linux_syscalls::rt_sigprocmask(SIG_BLOCK, &set, nullptr);
    } else if (info.si_code == SI_TKILL &&
               self.deleted.load(cpp::MemoryOrder::ACQUIRE)) {
      // forget() has taken it out of the registry.
      (void)current_thread().attrib->cleanup_stack.pop();
      return nullptr;
    }
  }
}

// Makes a timer of clockid that runs sev's function on a new thread, with the
// thread's attributes if sev has any.
LIBC_INLINE ErrorOr<timer_t> create(clockid_t clockid, const sigevent *sev) {
  if (sev->sigev_notify_function == nullptr)
    return Error(EINVAL);

  Handoff handoff;
  handoff.function = sev->sigev_notify_function;
  handoff.value = sev->sigev_value;
  handoff.timer = nullptr;

  pthread_attr_t attr = default_thread_attr();
  if (sev->sigev_notify_attributes != nullptr)
    attr = *static_cast<const pthread_attr_t *>(sev->sigev_notify_attributes);
  attr.__detachstate = PTHREAD_CREATE_DETACHED;

  // The thread starts with the signal blocked, which it inherits, so that the
  // signal cannot take its default action before the thread waits for it.
  sigset_t block = signals::empty_set();
  signals::add(block, TIMER_SIGNAL);
  sigset_t old;
  (void)linux_syscalls::rt_sigprocmask(SIG_BLOCK, &block, &old);
  pthread_t thread;
  int rc = create_thread(&thread, &attr, thread_main, &handoff);
  (void)linux_syscalls::rt_sigprocmask(SIG_SETMASK, &old, nullptr);
  if (rc != 0)
    return Error(rc);

  while (handoff.ready.load() == 0)
    (void)handoff.ready.wait(0);
  Timer *timer = handoff.timer;

  sigevent target{};
  target.sigev_notify = SIGEV_THREAD_ID;
  target.sigev_signo = TIMER_SIGNAL;
  target.sigev_value = sev->sigev_value;
  target.sigev_notify_thread_id = timer->tid;
  timer_t id = nullptr;
  auto made = linux_syscalls::timer_create(clockid, &target, &id);
  if (!made) {
    timer->start.store(FAILED);
    timer->start.notify_one();
    return Error(made.error());
  }

  timer->kernel_id = static_cast<int>(reinterpret_cast<long>(id));
  registry_lock.lock();
  timer->next = registry;
  registry = timer;
  (void)registry_lock.unlock();
  timer->start.store(GO);
  timer->start.notify_one();
  return id;
}

// Stops the thread of the timer with this kernel id, if it has one. The
// thread ends itself once it is out of the function.
LIBC_INLINE void forget(timer_t id) {
  int kernel_id = static_cast<int>(reinterpret_cast<long>(id));
  Timer *found = nullptr;
  registry_lock.lock();
  for (Timer **link = &registry; *link != nullptr; link = &(*link)->next) {
    if ((*link)->kernel_id == kernel_id) {
      found = *link;
      *link = found->next;
      break;
    }
  }
  // Under the lock, which the thread takes before it ends for another reason.
  if (found != nullptr) {
    const pid_t tid = found->tid;
    found->deleted.store(true, cpp::MemoryOrder::RELEASE);
    (void)linux_syscalls::tgkill(linux_syscalls::getpid(), tid, TIMER_SIGNAL);
  }
  (void)registry_lock.unlock();
}

} // namespace sigev_thread
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_TIME_LINUX_SIGEV_THREAD_H
