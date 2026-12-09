//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __fread_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__fread_chk.h"
#include "hdr/errno_macros.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(size_t, __fread_chk,
                   (void *buf, size_t size, size_t count, ::FILE *stream,
                    size_t buf_len)) {
  size_t total;
  if (__builtin_mul_overflow(size, count, &total)) {
    libc_errno = EOVERFLOW;
    return 0;
  }
  fortify::check_access("fread: prevented write past end of buffer", total,
                        buf_len);
  if (size == 0 || count == 0)
    return 0;
  auto result =
      reinterpret_cast<LIBC_NAMESPACE::File *>(stream)->read(buf, total);
  if (result.has_error())
    libc_errno = result.error;
  return result.value / size;
}

} // namespace LIBC_NAMESPACE_DECL
