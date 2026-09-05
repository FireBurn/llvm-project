//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Syscall wrapper for name_to_handle_at.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_NAME_TO_HANDLE_AT_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_NAME_TO_HANDLE_AT_H

#include "hdr/types/struct_file_handle.h"
#include "src/__support/OSUtil/linux/syscall.h" // syscall_checked
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

LIBC_INLINE ErrorOr<int> name_to_handle_at(int dirfd, const char *pathname,
                                           struct file_handle *handle,
                                           int *mount_id, int flags) {
  LIBC_SANITIZER_SYSCALL_PRE(name_to_handle_at, dirfd, pathname, handle,
                             mount_id, flags);
  auto syscall_ret = syscall_checked<int>(SYS_name_to_handle_at, dirfd,
                                          pathname, handle, mount_id, flags);
  LIBC_SANITIZER_SYSCALL_POST(name_to_handle_at,
                              syscall_result_to_long(syscall_ret), dirfd,
                              pathname, handle, mount_id, flags);
  return syscall_ret;
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_NAME_TO_HANDLE_AT_H
