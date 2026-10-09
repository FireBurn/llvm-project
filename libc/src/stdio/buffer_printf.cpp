//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Formatted output to a buffer for other functions of the library
///
//===----------------------------------------------------------------------===//

#include "src/stdio/buffer_printf.h"

#include "src/__support/CPP/limits.h"
#include "src/__support/arg_list.h"
#include "src/__support/printf_core/core_structs.h"
#include "src/__support/printf_core/error_mapper.h"
#include "src/__support/printf_core/printf_main.h"
#include "src/__support/printf_core/writer.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

ErrorOr<int> buffer_vprintf(char *__restrict buffer, size_t size,
                            const char *__restrict format, va_list vlist) {
  ArgList args(vlist);
  printf_core::Writer writer =
      printf_core::make_drop_overflow_writer(buffer, size > 0 ? size - 1 : 0);
  auto written = printf_core::printf_main(&writer, format, args);
  if (!written.has_value())
    return Error(printf_core::internal_error_to_errno(written.error()));
  if (size > 0) { // A buffer of no size may be a null pointer.
    printf_core::WriteBuffer<char> &out = writer.get_write_buffer();
    out.buff[out.buff_cur] = '\0';
  }
  if (written.value() > static_cast<size_t>(cpp::numeric_limits<int>::max()))
    return Error(
        printf_core::internal_error_to_errno(-printf_core::OVERFLOW_ERROR));
  return static_cast<int>(written.value());
}

ErrorOr<int> buffer_printf(char *__restrict buffer, size_t size,
                           const char *__restrict format, ...) {
  va_list vlist;
  va_start(vlist, format);
  auto written = buffer_vprintf(buffer, size, format, vlist);
  va_end(vlist);
  return written;
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL
