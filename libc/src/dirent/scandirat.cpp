//===-- Implementation of scandirat
//-----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// scandir of a directory named relative to a descriptor.
///
//===----------------------------------------------------------------------===//

#include "src/dirent/scandirat.h"

#include "hdr/fcntl_macros.h"
#include "src/__support/File/dir.h"
#include "src/__support/File/dir_scan_impl.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/openat.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/null_check.h"
#include "src/__support/macros/optimization.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, scandirat,
                   (int dirfd, const char *dir, struct dirent ***namelist,
                    int (*filter)(const struct dirent *),
                    int (*compare)(const struct dirent **,
                                   const struct dirent **))) {
  LIBC_CRASH_ON_NULLPTR(dir);
  LIBC_CRASH_ON_NULLPTR(namelist);

  *namelist = nullptr;

  const auto fd =
      linux_syscalls::openat(dirfd, dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC, 0);
  if (LIBC_UNLIKELY(!fd)) {
    libc_errno = fd.error();
    return -1;
  }
  const ErrorOr<Dir *> stream = Dir::fdopen(fd.value());
  if (LIBC_UNLIKELY(!stream)) {
    linux_syscalls::close(fd.value());
    libc_errno = stream.error();
    return -1;
  }

  const auto res = internal::scan_opened_impl<Dir>(stream, filter, compare);
  if (LIBC_UNLIKELY(!res)) {
    libc_errno = res.error();
    return -1;
  }

  *namelist = res.value().entries;
  return static_cast<int>(res.value().count);
}

} // namespace LIBC_NAMESPACE_DECL
