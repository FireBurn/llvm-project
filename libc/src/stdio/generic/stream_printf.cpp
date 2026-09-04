//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Formatted output to a stream for other functions of the library
///
//===----------------------------------------------------------------------===//

#include "src/stdio/generic/stream_printf.h"

#include "hdr/types/size_t.h"
#include "src/__support/CPP/limits.h"
#include "src/__support/arg_list.h"
#include "src/__support/printf_core/core_structs.h"
#include "src/__support/printf_core/error_mapper.h"
#include "src/__support/printf_core/vfprintf_internal.h"

#include <stdarg.h>

namespace LIBC_NAMESPACE_DECL {
namespace internal {

ErrorOr<int> stream_printf(::FILE *__restrict stream,
                           const char *__restrict format, ...) {
  va_list vlist;
  va_start(vlist, format);
  ArgList args(vlist); // This copies the list.
  va_end(vlist);
  auto written = printf_core::vfprintf_internal(stream, format, args);
  if (!written.has_value())
    return Error(printf_core::internal_error_to_errno(written.error()));
  if (written.value() > static_cast<size_t>(cpp::numeric_limits<int>::max()))
    return Error(
        printf_core::internal_error_to_errno(-printf_core::OVERFLOW_ERROR));
  return static_cast<int>(written.value());
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL
