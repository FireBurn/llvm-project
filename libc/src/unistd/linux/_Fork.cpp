//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of _Fork
///
//===----------------------------------------------------------------------===//

#include "src/unistd/_Fork.h"

#include "src/__support/OSUtil/linux/syscall_wrappers/fork.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/gettid.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/identifier.h"
#include "src/__support/threads/linux/setxid.h"
#include "src/__support/threads/robust_list.h"
#include "src/__support/threads/thread.h"
#include "src/sys/single_threaded/__libc_single_threaded.h"

namespace LIBC_NAMESPACE_DECL {

// fork without the pthread_atfork handlers. POSIX added this so a process
// can fork from a signal handler: running the handlers there is what makes
// fork itself unsafe to call from one.
LLVM_LIBC_FUNCTION(pid_t, _Fork, (void)) {
  pid_t parent_tid = internal::gettid();
  // Invalidate the parent's cached tid before forking, for the same reason
  // fork does: a signal handler running in the window after the syscall
  // would otherwise read the wrong one.
  if (ThreadAttributes *attrib = get_current_thread_attrib())
    robust::prepare_fork(attrib);
  internal::force_set_tid(0);
  ErrorOr<pid_t> ret = linux_syscalls::fork();

  if (ret && *ret == 0) {
    const pid_t child_tid = linux_syscalls::gettid();
    internal::force_set_tid(child_tid);
    internal::thread_creation_lock.reset();
    internal::free_threads_after_fork();
    __libc_single_threaded = 1;
    if (ThreadAttributes *attrib = get_current_thread_attrib())
      robust::reset_after_fork(attrib, static_cast<uint32_t>(parent_tid),
                               static_cast<uint32_t>(child_tid));
    return 0;
  }

  internal::force_set_tid(parent_tid);
  if (!ret) {
    libc_errno = ret.error();
    return -1;
  }
  return *ret;
}

} // namespace LIBC_NAMESPACE_DECL
