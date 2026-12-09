//===-- Implementation of __vsnprintf_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __vsnprintf_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__vsnprintf_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/stdio/vsnprintf.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __vsnprintf_chk,
                   (char *dst, size_t size, int, size_t dst_len,
                    const char *format, va_list args)) {
  fortify::check_access("vsnprintf: prevented write past end of buffer", size,
                        dst_len);
  return LIBC_NAMESPACE::vsnprintf(dst, size, format, args);
}

} // namespace LIBC_NAMESPACE_DECL
