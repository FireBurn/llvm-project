//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __stpcpy_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__stpcpy_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __stpcpy_chk,
                   (char *dst, const char *src, size_t dst_len)) {
  for (size_t i = 0;; ++i) {
    if (i >= dst_len)
      fortify::fail("stpcpy: prevented write past end of buffer");
    dst[i] = src[i];
    if (src[i] == '\0')
      return dst + i;
  }
}

} // namespace LIBC_NAMESPACE_DECL
