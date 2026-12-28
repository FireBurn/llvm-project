//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Syscall wrapper for fork.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_FORK_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_FORK_H

#include "hdr/signal_macros.h"
#include "hdr/types/pid_t.h"
#include "src/__support/OSUtil/linux/syscall.h" // syscall_checked
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers

#ifndef SYS_fork
#include "src/__support/OSUtil/linux/syscall_wrappers/clone.h"
// For the CLONE_* flags. Users of this header include it as well, and it does
// not go with hdr/sched_macros.h.
#include <linux/sched.h>
#endif

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

#ifndef SYS_fork
// Where the kernel stores the thread id of a new child, in the child's copy of
// the memory.
LIBC_INLINE_VAR pid_t fork_child_tid = 0;
#endif

LIBC_INLINE ErrorOr<pid_t> fork() {
#ifdef SYS_fork
  LIBC_SANITIZER_SYSCALL_PRE_0(fork);
  auto syscall_ret = syscall_checked<pid_t>(SYS_fork);
  LIBC_SANITIZER_SYSCALL_POST(fork, syscall_result_to_long(syscall_ret));
  return syscall_ret;
#else
  // The flags are those of glibc and bionic. Sandboxes that filter clone, such
  // as Chromium's, look for exactly these to recognize a fork.
  return clone(CLONE_CHILD_SETTID | CLONE_CHILD_CLEARTID | SIGCHLD,
               /*parent_tid=*/nullptr, /*tls=*/nullptr, &fork_child_tid);
#endif
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_FORK_H
