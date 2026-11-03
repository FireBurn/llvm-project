//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of pthread_cancel
///
//===----------------------------------------------------------------------===//

#include "src/pthread/pthread_cancel.h"

#include "hdr/errno_macros.h"
#include "hdr/signal_macros.h"
#include "hdr/time_macros.h"
#include "hdr/types/struct_itimerspec.h"
#include "hdr/types/struct_sigaction.h"
#include "hdr/types/struct_sigevent.h"
#include "hdr/types/timer_t.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getpid.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/tgkill.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/timer_create.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/timer_settime.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/cancel.h"
#include "src/__support/threads/thread.h"
#include "src/signal/linux/signal_utils.h"

namespace LIBC_NAMESPACE_DECL {

// Has the signal sent to the calling thread again and again. The thread stops
// that on leaving the call it is in.
static void repeat_signal(ThreadAttributes *attrib) {
  if (attrib->cancel_timer_running.load() != 0)
    return;
  struct sigevent event{};
  event.sigev_notify = SIGEV_THREAD_ID;
  event.sigev_signo = internal::CANCEL_SIGNAL;
  event.sigev_notify_thread_id = attrib->tid;
  attrib->cancel_timer = timer_t();
  if (!linux_syscalls::timer_create(CLOCK_MONOTONIC, &event,
                                    &attrib->cancel_timer))
    return;
  attrib->cancel_timer_running.store(1);
  struct itimerspec soon{};
  soon.it_value.tv_nsec = 1000 * 1000;
  soon.it_interval.tv_nsec = 10 * 1000 * 1000;
  (void)linux_syscalls::timer_settime(attrib->cancel_timer, 0, &soon, nullptr);
}

// The handler exists so the signal does not end the process, and so that a
// thread asked to stop at once does. For a thread cancelled the ordinary way
// the signal has done its job if it made a blocked call return, which takes the
// thread to its next cancellation point. If the thread was about to make the
// call the signal has to come again.
static void on_cancel_signal(int) {
  ThreadAttributes *attrib = get_current_thread_attrib();
  if (attrib == nullptr)
    return;
  if (attrib->cancel_state.load() != uint32_t(CancelState::ENABLE))
    return;
  if (attrib->cancel_type == uint32_t(CancelType::ASYNCHRONOUS))
    internal::cancel_self();
  if (attrib->in_cancellable_call.load() != 0)
    repeat_signal(attrib);
}

// Doing this here rather than at startup keeps the signal free for a process
// that never cancels anything. It is done each time, so that no thread sends
// the signal while another is still installing the handler.
static void install_handler() {
  struct sigaction action{};
  action.sa_handler = on_cancel_signal;
  action.sa_flags = 0; // No SA_RESTART: an interrupted call has to return.
  (void)unchecked_sigaction(internal::CANCEL_SIGNAL, &action, nullptr);
}

LLVM_LIBC_FUNCTION(int, pthread_cancel, (pthread_t th)) {
  auto *thread = reinterpret_cast<Thread *>(&th);
  ThreadAttributes *attrib = thread->attrib;
  if (attrib == nullptr)
    return ESRCH;

  install_handler();
  attrib->cancel_requested.store(1);

  // The request is set before the signal is sent, so a thread that reaches a
  // cancellation point without ever seeing the signal still stops. The signal
  // is only there to bring one back out of a call it would otherwise sit in.
  const int tid = attrib->tid;
  if (tid <= 0)
    return ESRCH;
  const ErrorOr<int> result = linux_syscalls::tgkill(
      linux_syscalls::getpid(), tid, internal::CANCEL_SIGNAL);
  // A thread that has finished but has not been joined is still a valid one.
  if (!result && result.error() != ESRCH)
    return result.error();
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
