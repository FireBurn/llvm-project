//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A scanf reader for wide strings, and what matches wide text
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDIO_SCANF_CORE_WIDE_STRING_READER_H
#define LLVM_LIBC_SRC_STDIO_SCANF_CORE_WIDE_STRING_READER_H

#include "hdr/types/wchar_t.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/wchar/character_converter.h"
#include "src/__support/wchar/mbstate.h"
#include "src/stdio/scanf_core/reader.h"

#include <stddef.h>

namespace LIBC_NAMESPACE_DECL {
namespace scanf_core {

// Reads a wide string one wide character at a time, so that field widths and
// %n count wide characters. The conversions which only take ASCII see any other
// character as OUTSIDE_ASCII, which none of them accepts. The rest ask for
// last_wide().
class WideStringReader : public Reader<WideStringReader> {
  static constexpr char OUTSIDE_ASCII = '\xff';

  const wchar_t *buffer;
  size_t buff_cur = 0;

public:
  static constexpr bool READS_WIDE = true;

  LIBC_INLINE explicit WideStringReader(
      const wchar_t *buffer LIBC_LIFETIMEBOUND)
      : buffer(buffer) {}

  LIBC_INLINE char getc() {
    wchar_t c = buffer[buff_cur];
    ++buff_cur;
    return c >= 0 && c < 0x80 ? static_cast<char>(c) : OUTSIDE_ASCII;
  }
  // A string ends at its terminator.
  LIBC_INLINE bool at_end() const {
    return buff_cur > 0 && buffer[buff_cur - 1] == L'\0';
  }
  LIBC_INLINE void ungetc(int) {
    if (buff_cur > 0)
      --buff_cur;
  }

  // The character the last getc() stood on.
  LIBC_INLINE wchar_t last_wide() const { return buffer[buff_cur - 1]; }
};

// Takes the first character off a piece of the format, which vswscanf has
// encoded as UTF-8 whatever the locale.
LIBC_INLINE wchar_t next_of_format(cpp::string_view &format) {
  internal::mbstate state;
  internal::CharacterConverter converter(&state, /*in_utf8=*/true);
  while (!format.empty() && !converter.isFull()) {
    if (converter.push(static_cast<char8_t>(format.front())) != 0)
      break;
    format.remove_prefix(1);
  }
  auto character = converter.pop_utf32();
  return character.has_value() ? static_cast<wchar_t>(character.value())
                               : L'\0';
}

// Whether a %[ directive takes a wide character. The parser's set has a bit for
// each byte, so the set is read again from the text of the directive.
LIBC_INLINE bool wide_set_contains(cpp::string_view directive, wchar_t wanted) {
  directive.remove_prefix(directive.find_first_of('[') + 1);
  directive.remove_suffix(1);
  const bool inverted = !directive.empty() && directive.front() == '^';
  if (inverted)
    directive.remove_prefix(1);

  bool found = false;
  while (!directive.empty() && !found) {
    wchar_t first = next_of_format(directive);
    wchar_t last = first;
    // A hyphen makes a range unless it is the first or the last of the set.
    if (directive.size() > 1 && directive.front() == '-') {
      directive.remove_prefix(1);
      last = next_of_format(directive);
    }
    found = (first <= wanted && wanted <= last) ||
            (last <= wanted && wanted <= first);
  }
  return found != inverted;
}

} // namespace scanf_core
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDIO_SCANF_CORE_WIDE_STRING_READER_H
