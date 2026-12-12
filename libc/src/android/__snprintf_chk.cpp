//===-- Implementation of __snprintf_chk ---*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/android/__snprintf_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/stdio/vsnprintf.h"
#include <stdarg.h>

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __snprintf_chk,
                   (char *dst, size_t size, int, size_t dst_len,
                    const char *format, ...)) {
  fortify::check_access("snprintf: prevented write past end of buffer", size,
                        dst_len);
  va_list args;
  va_start(args, format);
  int result = LIBC_NAMESPACE::vsnprintf(dst, size, format, args);
  va_end(args);
  return result;
}

} // namespace LIBC_NAMESPACE_DECL
