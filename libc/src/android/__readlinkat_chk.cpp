//===-- Implementation of __readlinkat_chk ---*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/android/__readlinkat_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/unistd/readlinkat.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, __readlinkat_chk,
                   (int dirfd, const char *path, char *buf, size_t size,
                    size_t buf_size)) {
  fortify::check_io_count("readlinkat: prevented write past end of buffer",
                          size, buf_size);
  return LIBC_NAMESPACE::readlinkat(dirfd, path, buf, size);
}

} // namespace LIBC_NAMESPACE_DECL
