//===-- Implementation of __strcpy_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strcpy_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strcpy_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __strcpy_chk,
                   (char *dst, const char *src, size_t dst_len)) {
  for (size_t i = 0;; ++i) {
    if (i >= dst_len)
      fortify::fail("strcpy: prevented write past end of buffer");
    dst[i] = src[i];
    if (src[i] == '\0')
      return dst;
  }
}

} // namespace LIBC_NAMESPACE_DECL
