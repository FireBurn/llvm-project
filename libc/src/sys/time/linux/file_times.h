//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Sets the times of a file from a pair of timevals
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_SYS_TIME_LINUX_FILE_TIMES_H
#define LLVM_LIBC_SRC_SYS_TIME_LINUX_FILE_TIMES_H

#include "hdr/errno_macros.h"
#include "hdr/types/struct_timespec.h"
#include "hdr/types/struct_timeval.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/utimensat.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Calls utimensat, which takes timespecs, with the access and the modification
// time in `times`. The current time is set if that is null.
LIBC_INLINE ErrorOr<int> set_file_times(int dirfd, const char *path,
                                        const struct timeval *times,
                                        int flags) {
  if (times == nullptr)
    return linux_syscalls::utimensat(dirfd, path, nullptr, flags);

  struct timespec converted[2];
  for (int i = 0; i < 2; ++i) {
    if (times[i].tv_usec < 0 || times[i].tv_usec >= 1000000)
      return Error(EINVAL);
    converted[i].tv_sec = times[i].tv_sec;
    converted[i].tv_nsec =
        static_cast<decltype(converted[i].tv_nsec)>(times[i].tv_usec * 1000);
  }
  return linux_syscalls::utimensat(dirfd, path, converted, flags);
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_SYS_TIME_LINUX_FILE_TIMES_H
