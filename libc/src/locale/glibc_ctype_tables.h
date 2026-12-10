//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The character tables glibc keeps in a locale object.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_LOCALE_GLIBC_CTYPE_TABLES_H
#define LLVM_LIBC_SRC_LOCALE_GLIBC_CTYPE_TABLES_H

#include "src/__support/ctype_utils.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// Indexed from -128 to 255, with glibc's bit for each class. Only ASCII is
// classified, in the UTF-8 locale as well, since no other byte is a character.
struct GlibcCtypeTables {
  static constexpr int FIRST = -128;
  static constexpr int SIZE = 384;

  unsigned short classes[SIZE];
  int lower[SIZE];
  int upper[SIZE];

  LIBC_INLINE constexpr GlibcCtypeTables() : classes(), lower(), upper() {
    for (int i = 0; i < SIZE; ++i) {
      int c = FIRST + i;
      lower[i] = c;
      upper[i] = c;
      if (c < 0 || c > 127)
        continue;
      char ch = static_cast<char>(c);
      lower[i] = internal::tolower(ch);
      upper[i] = internal::toupper(ch);

      bool graph = c > ' ' && c < 127;
      unsigned bits = 0;
      bits |= (c == ' ' || c == '\t') ? 1u << 0 : 0;              // blank
      bits |= (c < ' ' || c == 127) ? 1u << 1 : 0;                 // cntrl
      bits |= (graph && !internal::isalnum(ch)) ? 1u << 2 : 0;     // punct
      bits |= internal::isalnum(ch) ? 1u << 3 : 0;                 // alnum
      bits |= internal::isupper(ch) ? 1u << 8 : 0;                 // upper
      bits |= internal::islower(ch) ? 1u << 9 : 0;                 // lower
      bits |= internal::isalpha(ch) ? 1u << 10 : 0;                // alpha
      bits |= internal::isdigit(ch) ? 1u << 11 : 0;                // digit
      bool hex = internal::isdigit(ch) || ((c | 32) >= 'a' && (c | 32) <= 'f');
      bits |= hex ? 1u << 12 : 0;                                  // xdigit
      bits |= internal::isspace(ch) ? 1u << 13 : 0;                // space
      bits |= (graph || c == ' ') ? 1u << 14 : 0;                  // print
      bits |= graph ? 1u << 15 : 0;                                // graph
      classes[i] = static_cast<unsigned short>(bits);
    }
  }
};

LIBC_INLINE_VAR constexpr GlibcCtypeTables GLIBC_CTYPE_TABLES;

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_LOCALE_GLIBC_CTYPE_TABLES_H
