//===-- Implementation of __strlcpy_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strlcpy_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strlcpy_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/strlcpy.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(size_t, __strlcpy_chk,
                   (char *dst, const char *src, size_t size, size_t dst_len)) {
  fortify::check_access("strlcpy: prevented write past end of buffer", size,
                        dst_len);
  return LIBC_NAMESPACE::strlcpy(dst, src, size);
}

} // namespace LIBC_NAMESPACE_DECL
