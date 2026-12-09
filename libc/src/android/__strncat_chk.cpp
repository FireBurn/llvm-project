//===-- Implementation of __strncat_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strncat_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strncat_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __strncat_chk,
                   (char *dst, const char *src, size_t len, size_t dst_len)) {
  if (len == 0)
    return dst;
  size_t i = fortify::checked_length(dst, dst_len);
  // The terminator is written even when len stops the copy, so it needs room.
  for (; len != 0 && *src != '\0'; --len, ++i, ++src) {
    if (i >= dst_len - 1)
      fortify::fail("strncat: prevented write past end of buffer");
    dst[i] = *src;
  }
  dst[i] = '\0';
  return dst;
}

} // namespace LIBC_NAMESPACE_DECL
