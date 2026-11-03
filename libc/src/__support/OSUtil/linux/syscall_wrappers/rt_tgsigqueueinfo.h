//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// This file contains the wrapper of the rt_tgsigqueueinfo system call.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_SYSCALL_WRAPPERS_RT_TGSIGQUEUEINFO_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_SYSCALL_WRAPPERS_RT_TGSIGQUEUEINFO_H

#include "hdr/types/pid_t.h"
#include "hdr/types/siginfo_t.h"
#include "src/__support/OSUtil/linux/syscall.h" // syscall_checked
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

LIBC_INLINE ErrorOr<int> rt_tgsigqueueinfo(pid_t tgid, pid_t tid, int sig,
                                           siginfo_t *info) {
  LIBC_SANITIZER_SYSCALL_PRE(rt_tgsigqueueinfo, tgid, tid, sig, info);
  auto syscall_ret =
      syscall_checked<int>(SYS_rt_tgsigqueueinfo, tgid, tid, sig, info);
  LIBC_SANITIZER_SYSCALL_POST(rt_tgsigqueueinfo,
                              syscall_result_to_long(syscall_ret), tgid, tid,
                              sig, info);
  return syscall_ret;
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_SYSCALL_WRAPPERS_RT_TGSIGQUEUEINFO_H
