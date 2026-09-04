//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The status of a file
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_STAT_STAT_AT_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_STAT_STAT_AT_H

#include "hdr/fcntl_macros.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

#include <sys/syscall.h> // For syscall numbers

#ifdef SYS_newfstatat
#include "src/__support/OSUtil/linux/syscall_wrappers/newfstatat.h"
#ifdef SYS_fstat
#include "src/__support/OSUtil/linux/syscall_wrappers/fstat.h"
#endif
#else
#include "src/__support/OSUtil/linux/stat/stat_via_statx.h"
#endif

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Reads the status of a file, as fstatat does. The older call comes first where
// there is one: a seccomp filter written before statx may refuse it, and
// Android's ends the program.
LIBC_INLINE ErrorOr<void> stat_at(int dirfd, const char *__restrict path,
                                  int flags, struct stat *__restrict statbuf) {
#ifdef SYS_newfstatat
#ifdef SYS_fstat
  // Android's filters allow fstat but not newfstatat with an empty path.
  if (flags == AT_EMPTY_PATH && dirfd >= 0 && path[0] == '\0') {
    ErrorOr<int> result = linux_syscalls::fstat(dirfd, statbuf);
    if (!result)
      return Error(result.error());
    return {};
  }
#endif
  ErrorOr<int> result = linux_syscalls::newfstatat(dirfd, path, statbuf, flags);
  if (!result)
    return Error(result.error());
  return {};
#else
  return stat_via_statx(dirfd, path, flags, statbuf);
#endif
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_STAT_STAT_AT_H
