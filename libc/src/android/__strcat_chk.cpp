//===-- Implementation of __strcat_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strcat_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strcat_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __strcat_chk,
                   (char *dst, const char *src, size_t dst_len)) {
  for (size_t i = fortify::checked_length(dst, dst_len);; ++i, ++src) {
    if (i >= dst_len)
      fortify::fail("strcat: prevented write past end of buffer");
    dst[i] = *src;
    if (*src == '\0')
      return dst;
  }
}

} // namespace LIBC_NAMESPACE_DECL
