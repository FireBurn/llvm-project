//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Syscall wrapper for newfstatat.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_NEWFSTATAT_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_NEWFSTATAT_H

#include "hdr/types/struct_stat.h"
#include "src/__support/OSUtil/linux/syscall.h" // syscall_checked
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

LIBC_INLINE ErrorOr<int> newfstatat(int dfd, const char *path, struct stat *buf,
                                    int flags) {
  LIBC_SANITIZER_SYSCALL_PRE(newfstatat, dfd, path, buf, flags);
  auto syscall_ret =
      syscall_checked<int>(SYS_newfstatat, dfd, path, buf, flags);
  LIBC_SANITIZER_SYSCALL_POST(newfstatat, syscall_result_to_long(syscall_ret),
                              dfd, path, buf, flags);
  return syscall_ret;
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_NEWFSTATAT_H
