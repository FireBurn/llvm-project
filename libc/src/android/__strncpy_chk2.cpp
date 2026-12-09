//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strncpy_chk2.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strncpy_chk2.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __strncpy_chk2,
                   (char *dst, const char *src, size_t len, size_t dst_len,
                    size_t src_len)) {
  fortify::check_access("strncpy: prevented write past end of buffer", len,
                        dst_len);
  size_t i = 0;
  for (; i < len; ++i) {
    if (i >= src_len)
      fortify::fail("strncpy: detected read past end of buffer");
    dst[i] = src[i];
    if (src[i] == '\0')
      break;
  }
  for (; i < len; ++i)
    dst[i] = '\0';
  return dst;
}

} // namespace LIBC_NAMESPACE_DECL
