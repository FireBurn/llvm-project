//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __readlinkat_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__readlinkat_chk.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/readlinkat.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, __readlinkat_chk,
                   (int dirfd, const char *path, char *buf, size_t size,
                    size_t buf_size)) {
  fortify::check_io_count("readlinkat: prevented write past end of buffer",
                          size, buf_size);
  auto result = linux_syscalls::readlinkat(dirfd, path, buf, size);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
