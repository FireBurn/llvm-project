//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Runs a function on every thread of the process, and changes credentials.
///
/// The other threads are found in /proc/self/task and sent SETXID_SIGNAL.
/// Each one's handler adds the thread to a list and waits. Once a scan of
/// /proc/self/task finds no thread missing from the list, every thread calls
/// the function, and they all return together. Holding
/// thread_creation_lock for the whole of it keeps the set of threads from
/// growing, and a thread waiting in the handler cannot exit, so the last scan
/// is complete.
///
//===----------------------------------------------------------------------===//

#include "src/__support/threads/linux/setxid.h"

#include "hdr/fcntl_macros.h"
#include "hdr/signal_macros.h"
#include "hdr/types/pid_t.h"
#include "hdr/types/sigset_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_sigaction.h"
#include "hdr/unistd_macros.h"
#include "src/__support/CPP/atomic.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getdents64.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getpid.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/gettid.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/lseek.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/openat.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/read.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/tgkill.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"
#include "src/__support/threads/linux/futex_utils.h"
#include "src/__support/time/abs_timeout.h"
#include "src/__support/time/clock_gettime.h"
#include "src/signal/linux/signal_utils.h"
#include "src/stdlib/abort_utils.h"
#include "src/sys/single_threaded/__libc_single_threaded.h"

#include <linux/errno.h>

namespace LIBC_NAMESPACE_DECL {
namespace internal {

namespace {

struct Waiter {
  pid_t tid;
  Waiter *next;
};

// What the handlers read. It is only written with thread_creation_lock held,
// and while no handler of an earlier broadcast is still running.
struct Broadcast {
  ThreadFn fn = nullptr;
  long args[3] = {};
  cpp::Atomic<Waiter *> waiters{nullptr};
  // How many threads are in the list, have made the call, and have left.
  Futex registered{0};
  Futex finished{0};
  Futex left{0};
  // Moves from COLLECT to RUN to RELEASE.
  Futex phase{0};
  cpp::Atomic<int> failed{0};
};

enum : FutexWordType { IDLE, COLLECT, RUN, RELEASE };

} // anonymous namespace

static Broadcast request;

LIBC_INLINE static void wait_while(Futex &word, FutexWordType value) {
  while (word.load() == value)
    word.wait(value);
}

static void handler(int, siginfo_t *, void *) {
  // A signal left queued from an earlier broadcast arrives with nothing to
  // do, as does one sent before the thread had blocked it for the handler.
  if (request.phase.load() != COLLECT)
    return;
  pid_t self = linux_syscalls::gettid();
  for (Waiter *w = request.waiters.load(); w; w = w->next)
    if (w->tid == self)
      return;

  // Counted before it is listed: setxid reads the count once every thread is
  // in the list.
  request.registered.fetch_add(1);
  Waiter me{self, request.waiters.load()};
  while (!request.waiters.compare_exchange_strong(me.next, &me))
    ;
  request.registered.notify_one();

  wait_while(request.phase, COLLECT);
  if (!request.fn(request.args[0], request.args[1], request.args[2]))
    request.failed.store(1);
  request.finished.fetch_add(1);
  request.finished.notify_one();

  wait_while(request.phase, RUN);
  request.left.fetch_add(1);
  request.left.notify_one();
}

static void install_handler() {
  struct sigaction action{};
  action.sa_sigaction = handler;
  action.sa_flags = SA_SIGINFO | SA_RESTART;
  action.sa_mask = signals::full_set();
  (void)unchecked_sigaction(SETXID_SIGNAL, &action, nullptr);
}

LIBC_INLINE static bool listed(pid_t tid) {
  for (Waiter *w = request.waiters.load(); w; w = w->next)
    if (w->tid == tid)
      return true;
  return false;
}

// Whether the thread will run a handler. The first thread of a process stays
// listed after it exits, for as long as others run, and the workers of an
// io_uring are listed but never return to user space. |fd| is /proc/self/task.
static bool runs_handlers(int fd, const char *tid) {
  char path[32];
  size_t length = 0;
  for (; tid[length] != '\0' && length < 16; ++length)
    path[length] = tid[length];
  __builtin_memcpy(path + length, "/stat", sizeof("/stat"));
  ErrorOr<int> stat = linux_syscalls::openat(fd, path, O_RDONLY | O_CLOEXEC, 0);
  if (!stat)
    return stat.error() != ENOENT;
  char text[256];
  ErrorOr<ssize_t> size = linux_syscalls::read(*stat, text, sizeof(text) - 1);
  linux_syscalls::close(*stat);
  if (!size)
    return size.error() != ESRCH;
  text[*size] = '\0';

  // "tid (name) state ppid pgrp session tty_nr tpgid flags". The name may hold
  // spaces and parentheses.
  const char *at = nullptr;
  for (const char *p = text; *p != '\0'; ++p)
    if (*p == ')')
      at = p;
  if (at == nullptr || at[1] == '\0')
    return true;
  at += 2;
  if (*at == 'Z' || *at == 'X')
    return false;
  for (int spaces = 0; spaces < 6; ++at) {
    if (*at == '\0')
      return true;
    if (*at == ' ')
      ++spaces;
  }
  constexpr unsigned long LIBC_PF_IO_WORKER = 0x10;
  unsigned long flags = 0;
  for (; *at >= '0' && *at <= '9'; ++at)
    flags = flags * 10 + static_cast<unsigned long>(*at - '0');
  return (flags & LIBC_PF_IO_WORKER) == 0;
}

// Signals every thread in /proc/self/task, open as |fd|, that is not in the
// list yet, and says how many it signalled.
static ErrorOr<int> signal_unlisted(int fd, pid_t pid, pid_t self) {
  ErrorOr<off_t> rewound = linux_syscalls::lseek(fd, 0, SEEK_SET);
  if (!rewound)
    return Error(rewound.error());
  int signalled = 0;
  alignas(8) char buffer[2048];
  for (;;) {
    ErrorOr<size_t> entries =
        linux_syscalls::getdents64(fd, buffer, sizeof(buffer));
    if (!entries)
      return Error(entries.error());
    long size = static_cast<long>(*entries);
    if (size == 0)
      break;
    for (long offset = 0; offset < size;) {
      // struct linux_dirent64: d_ino, d_off, d_reclen, d_type, d_name.
      const char *entry = buffer + offset;
      unsigned short reclen;
      __builtin_memcpy(&reclen, entry + 16, sizeof(reclen));
      offset += reclen;
      const char *name = entry + 19;
      if (*name < '0' || *name > '9')
        continue;
      const char *digits = name;
      pid_t tid = 0;
      for (; *name >= '0' && *name <= '9'; ++name)
        tid = tid * 10 + (*name - '0');
      if (tid == self || listed(tid) || !runs_handlers(fd, digits))
        continue;
      if (linux_syscalls::tgkill(pid, tid, SETXID_SIGNAL))
        ++signalled;
    }
  }
  return signalled;
}

// Waits for the count to pass |value|, or for a moment to go by: a thread
// signalled just as it was exiting never answers.
static void wait_briefly(Futex &word, FutexWordType value) {
  timespec now;
  if (internal::clock_gettime(CLOCK_MONOTONIC, &now).has_value()) {
    now.tv_nsec += 10'000'000;
    if (now.tv_nsec >= 1'000'000'000) {
      now.tv_nsec -= 1'000'000'000;
      ++now.tv_sec;
    }
    auto timeout = AbsTimeout::from_timespec(now, /*realtime=*/false);
    if (timeout.has_value()) {
      (void)word.wait(value, timeout.value());
      return;
    }
  }
  (void)word.wait(value);
}

ErrorOr<int> run_on_every_thread(ThreadFn fn, long arg0, long arg1, long arg2) {
  // Signals are blocked first, since a handler may change the credentials too.
  // SETXID_SIGNAL is open until the lock is held, even if the caller had it
  // blocked: the thread that holds the lock may be changing the credentials
  // itself, and waits for this one to answer.
  sigset_t others = signals::full_set();
  signals::remove(others, SETXID_SIGNAL);
  sigset_t old_mask;
  (void)signals::set_mask(others, &old_mask);
  thread_creation_lock.lock();
  (void)signals::block_all();

  // The list of threads is opened first, so that a process without /proc is
  // told so while its credentials are still those of every thread.
  int fd = -1;
  if (!__libc_single_threaded) {
    ErrorOr<int> opened = linux_syscalls::openat(
        AT_FDCWD, "/proc/self/task", O_RDONLY | O_DIRECTORY | O_CLOEXEC, 0);
    if (!opened) {
      thread_creation_lock.unlock();
      (void)signals::set_mask(old_mask);
      return Error(opened.error());
    }
    fd = *opened;
  }

  ErrorOr<int> result = fn(arg0, arg1, arg2);
  if (!result || fd < 0) {
    if (fd >= 0)
      linux_syscalls::close(fd);
    thread_creation_lock.unlock();
    (void)signals::set_mask(old_mask);
    return result;
  }

  // Done each time, so that a child forked half way through the first time has
  // nothing to repair.
  install_handler();
  request.fn = fn;
  request.args[0] = arg0;
  request.args[1] = arg1;
  request.args[2] = arg2;
  request.waiters.store(nullptr);
  request.registered = 0;
  request.finished = 0;
  request.left = 0;
  request.failed.store(0);
  request.phase = COLLECT;

  pid_t pid = linux_syscalls::getpid();
  pid_t self = linux_syscalls::gettid();
  bool complete = true;
  for (;;) {
    FutexWordType before = request.registered.load();
    auto signalled = signal_unlisted(fd, pid, self);
    if (!signalled.has_value()) {
      complete = false;
      break;
    }
    if (signalled.value() == 0)
      break;
    wait_briefly(request.registered, before);
  }

  request.phase = RUN;
  request.phase.notify_all();
  FutexWordType registered = request.registered.load();
  for (FutexWordType n; (n = request.finished.load()) != registered;)
    request.finished.wait(n);

  request.phase = RELEASE;
  request.phase.notify_all();
  for (FutexWordType n; (n = request.left.load()) != registered;)
    request.left.wait(n);
  request.phase = IDLE;
  // Read before the lock is released, as the next change clears it.
  bool failed = request.failed.load() != 0;

  linux_syscalls::close(fd);
  thread_creation_lock.unlock();
  (void)signals::set_mask(old_mask);

  // A list that could not be read to the end leaves no knowing which
  // threads were reached.
  if (failed || !complete)
    abort_utils::abort();
  return result;
}

ErrorOr<int> setxid(ThreadFn fn, long arg0, long arg1, long arg2) {
#ifdef LIBC_TARGET_OS_IS_ANDROID
  // Android's own programs count on this: the threads of ueventd each switch to
  // the group of the device node they are about to make.
  return fn(arg0, arg1, arg2);
#else
  return run_on_every_thread(fn, arg0, arg1, arg2);
#endif
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL
