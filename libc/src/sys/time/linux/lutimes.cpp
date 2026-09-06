//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of lutimes
///
//===----------------------------------------------------------------------===//

#include "src/sys/time/lutimes.h"
#include "hdr/fcntl_macros.h"
#include "hdr/types/struct_timeval.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/sys/time/linux/file_times.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, lutimes,
                   (const char *path, const struct timeval times[2])) {
  // Unlike utimes, this sets the times of a symbolic link itself.
  auto result =
      internal::set_file_times(AT_FDCWD, path, times, AT_SYMLINK_NOFOLLOW);
  if (!result.has_value()) {
    libc_errno = result.error();
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
