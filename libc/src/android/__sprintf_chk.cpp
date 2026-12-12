//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __sprintf_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__sprintf_chk.h"
#include "hdr/stdint_proxy.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/stdio/buffer_printf.h"
#include <stdarg.h>

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __sprintf_chk,
                   (char *dst, int, size_t dst_len, const char *format, ...)) {
  // An unknown destination size arrives as SIZE_MAX.
  size_t limit = dst_len == SIZE_MAX ? SIZE_MAX / 2 : dst_len;
  va_list args;
  va_start(args, format);
  auto result = internal::buffer_vprintf(dst, limit, format, args);
  va_end(args);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  fortify::check_access("sprintf: prevented write past end of buffer",
                        static_cast<size_t>(result.value()) + 1, dst_len);
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
