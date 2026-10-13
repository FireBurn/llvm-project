//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of vswscanf that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/wchar/vswscanf_impl.h"

#include "hdr/errno_macros.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/wchar_t.h"
#include "src/__support/arg_list.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/wchar/character_converter.h"
#include "src/__support/wchar/mbstate.h"
#include "src/stdio/scanf_core/scanf_main.h"
#include "src/stdio/scanf_core/wide_string_reader.h"
#include "src/string/string_length.h"
#include <stdarg.h>

namespace LIBC_NAMESPACE_DECL {

// The parser reads bytes, so it is given the format as UTF-8. This does not
// depend on the locale. The result comes from malloc.
static ErrorOr<char *> encode_format(const wchar_t *format) {
  constexpr size_t MAX_BYTES = 4;
  const size_t len = internal::string_length(format);
  char *out = reinterpret_cast<char *>(malloc(len * MAX_BYTES + 1));
  if (out == nullptr)
    return Error(ENOMEM);

  size_t used = 0;
  internal::mbstate state;
  internal::CharacterConverter converter(&state, /*in_utf8=*/true);
  for (size_t i = 0; i < len; ++i) {
    if (converter.push(static_cast<char32_t>(format[i])) != 0) {
      free(out);
      return Error(EILSEQ);
    }
    while (!converter.isEmpty())
      out[used++] = static_cast<char>(converter.pop_utf8().value());
  }
  out[used] = '\0';
  return out;
}

namespace internal {

ErrorOr<int> vswscanf_impl(const wchar_t *__restrict buffer,
                           const wchar_t *__restrict format, va_list vlist) {
  if (buffer == nullptr || format == nullptr)
    return Error(EINVAL);

  auto encoded = encode_format(format);
  if (!encoded)
    return Error(encoded.error());

  internal::ArgList args(vlist);
  scanf_core::WideStringReader reader(buffer);
  auto result = scanf_core::scanf_main(&reader, encoded.value(), args);
  free(encoded.value());
  return result;
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
