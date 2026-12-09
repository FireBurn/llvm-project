//===----------------------------------------------------------------------===//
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
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/stdio/buffer_printf.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __vsnprintf_chk,
                   (char *dst, size_t size, int, size_t dst_len,
                    const char *format, va_list args)) {
  fortify::check_access("vsnprintf: prevented write past end of buffer", size,
                        dst_len);
  auto result = internal::buffer_vprintf(dst, size, format, args);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
