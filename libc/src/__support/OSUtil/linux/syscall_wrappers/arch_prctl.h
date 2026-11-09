//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Syscall wrapper for arch_prctl.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_SYSCALL_WRAPPERS_ARCH_PRCTL_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_SYSCALL_WRAPPERS_ARCH_PRCTL_H

#include "src/__support/OSUtil/linux/syscall.h" // For syscall_checked.
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers.

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

LIBC_INLINE ErrorOr<int> arch_prctl(int code, unsigned long addr) {
  LIBC_SANITIZER_SYSCALL_PRE(arch_prctl, code, addr);
  auto syscall_ret = syscall_checked<int>(SYS_arch_prctl, code, addr);
  LIBC_SANITIZER_SYSCALL_POST(arch_prctl, syscall_result_to_long(syscall_ret),
                              code, addr);
  return syscall_ret;
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_SYSCALL_WRAPPERS_ARCH_PRCTL_H
