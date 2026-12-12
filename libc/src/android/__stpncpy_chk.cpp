//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __stpncpy_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__stpncpy_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/memory_utils/inline_memset.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __stpncpy_chk,
                   (char *dst, const char *src, size_t n, size_t dst_len)) {
  fortify::check_access("stpncpy: prevented write past end of buffer", n,
                        dst_len);
  const size_t length = internal::strnlen(src, n);
  inline_memcpy(dst, src, length);
  inline_memset(dst + length, 0, n - length);
  return dst + length;
}

} // namespace LIBC_NAMESPACE_DECL
