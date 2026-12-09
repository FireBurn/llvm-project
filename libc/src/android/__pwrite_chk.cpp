//===-- Implementation of __pwrite_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __pwrite_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__pwrite_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/unistd/pwrite.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, __pwrite_chk,
                   (int fd, const void *buf, size_t count, off_t offset,
                    size_t buf_len)) {
  fortify::check_io_count("pwrite: prevented read past end of buffer", count,
                          buf_len);
  return LIBC_NAMESPACE::pwrite(fd, buf, count, offset);
}

} // namespace LIBC_NAMESPACE_DECL
