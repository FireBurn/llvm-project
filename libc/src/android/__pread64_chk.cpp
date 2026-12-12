//===-- Implementation of __pread64_chk ---*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/android/__pread64_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/unistd/pread.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, __pread64_chk,
                   (int fd, void *buf, size_t count, off_t offset,
                    size_t buf_size)) {
  fortify::check_io_count("pread64: prevented write past end of buffer", count,
                          buf_size);
  return LIBC_NAMESPACE::pread(fd, buf, count, offset);
}

} // namespace LIBC_NAMESPACE_DECL
