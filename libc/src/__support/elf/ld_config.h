//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Search paths from Android's linker configuration.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_LD_CONFIG_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_LD_CONFIG_H

#include "hdr/types/size_t.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// The configuration of its own which a program inside an APEX is given:
// /apex/NAME/bin/program is covered by /linkerconfig/NAME/ld.config.txt.
// Returns false for a program which is in no APEX.
LIBC_INLINE bool apex_ld_config(const char *program, char *out,
                                size_t capacity) {
  const char *prefix = "/apex/";
  for (; *prefix != '\0'; ++prefix, ++program)
    if (*program != *prefix)
      return false;
  size_t length = 0;
  while (program[length] != '\0' && program[length] != '/' &&
         program[length] != '@')
    ++length;
  size_t n = 0;
  auto put = [&](const char *text, size_t size) {
    for (size_t i = 0; i < size && n < capacity; ++i)
      out[n++] = text[i];
  };
  put("/linkerconfig/", sizeof("/linkerconfig/") - 1);
  put(program, length);
  put("/ld.config.txt", sizeof("/ld.config.txt"));
  return length > 0 && n > 0 && out[n - 1] == '\0';
}

// Reads the directories to search out of an ld.config.txt, as Android's
// linkerconfig writes it. The file opens with lines naming the section for a
// program by the directory it is in:
//
//   dir.vendor = /vendor/bin/
//   [vendor]
//   namespace.default.search.paths = /vendor/${LIB}
//   namespace.vndk.search.paths += /apex/com.android.vndk/${LIB}
//
// The directories of every namespace in the program's section are listed, in
// the order of the file, which puts the default namespace first. Namespaces
// are not kept apart: this finds what a program could load, and does not
// refuse what it could not.
//
// The file is large, so it is taken a character at a time.
class LdConfigPaths {
public:
  LIBC_INLINE LdConfigPaths(const char *program, char *list, size_t capacity)
      : program_(program), list_(list), capacity_(capacity) {
    list_[0] = '\0';
  }

  LIBC_INLINE void feed(char c) {
    if (c == '\n') {
      finish();
      return;
    }
    if (line_length_ + 1 < sizeof(line_))
      line_[line_length_++] = c;
    else
      too_long_ = true;
  }

  // Ends the last line, which need not have had a newline, and returns the
  // length of the list.
  LIBC_INLINE size_t finish() {
    line_[line_length_] = '\0';
    if (!too_long_)
      take_line();
    line_length_ = 0;
    too_long_ = false;
    return length_;
  }

private:
  static constexpr size_t MAX_LINE = 512;
  static constexpr size_t MAX_SECTION = 64;

  LIBC_INLINE static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r';
  }

  // The rest of text after prefix, or null where it does not start with it.
  LIBC_INLINE static const char *after(const char *text, const char *prefix) {
    for (; *prefix != '\0'; ++prefix, ++text)
      if (*text != *prefix)
        return nullptr;
    return text;
  }

  LIBC_INLINE void take_line() {
    const char *line = line_;
    while (is_space(*line))
      ++line;
    if (*line == '[') {
      const char *a = line + 1;
      const char *b = section_;
      while (*b != '\0' && *a == *b) {
        ++a;
        ++b;
      }
      selected_ = section_[0] != '\0' && *b == '\0' && *a == ']';
      return;
    }

    const char *equals = line;
    while (*equals != '\0' && *equals != '=')
      ++equals;
    if (*equals == '\0')
      return;
    const char *value = equals + 1;
    while (is_space(*value))
      ++value;
    size_t key = static_cast<size_t>(equals - line);
    if (key > 0 && line[key - 1] == '+')
      --key;
    while (key > 0 && is_space(line[key - 1]))
      --key;

    if (const char *name = after(line, "dir.")) {
      // The first directory the program is under names its section.
      const char *rest = after(program_, value);
      if (section_[0] != '\0' || rest == nullptr || *value == '\0')
        return;
      size_t n = 0;
      while (value[n] != '\0')
        ++n;
      if (value[n - 1] != '/' && *rest != '/')
        return;
      const size_t length = key - static_cast<size_t>(name - line);
      if (length + 1 > sizeof(section_))
        return;
      for (size_t i = 0; i < length; ++i)
        section_[i] = name[i];
      section_[length] = '\0';
      return;
    }

    constexpr const char SUFFIX[] = ".search.paths";
    constexpr size_t SUFFIX_LENGTH = sizeof(SUFFIX) - 1;
    if (!selected_ || after(line, "namespace.") == nullptr ||
        key < SUFFIX_LENGTH ||
        after(line + key - SUFFIX_LENGTH, SUFFIX) == nullptr)
      return;
    add(value);
  }

  // Appends a directory, with ${LIB} expanded, unless it is listed already.
  LIBC_INLINE void add(const char *value) {
    char dir[MAX_LINE];
    size_t n = 0;
    while (*value != '\0' && !is_space(*value)) {
      if (const char *rest = after(value, "${LIB}")) {
        for (const char *p = sizeof(void *) == 8 ? "lib64" : "lib";
             *p != '\0' && n + 1 < sizeof(dir); ++p)
          dir[n++] = *p;
        value = rest;
        continue;
      }
      if (n + 1 >= sizeof(dir))
        return;
      dir[n++] = *value++;
    }
    dir[n] = '\0';
    if (n == 0)
      return;

    for (size_t i = 0; i < length_;) {
      size_t k = 0;
      while (k < n && i + k < length_ && list_[i + k] == dir[k])
        ++k;
      if (k == n && (list_[i + k] == ':' || list_[i + k] == '\0'))
        return;
      while (i < length_ && list_[i] != ':')
        ++i;
      ++i;
    }
    const size_t separator = length_ > 0 ? 1 : 0;
    if (length_ + separator + n + 1 > capacity_)
      return;
    if (separator)
      list_[length_++] = ':';
    for (size_t i = 0; i < n; ++i)
      list_[length_++] = dir[i];
    list_[length_] = '\0';
  }

  const char *program_;
  char *list_;
  size_t capacity_;
  size_t length_ = 0;
  char line_[MAX_LINE];
  size_t line_length_ = 0;
  bool too_long_ = false;
  char section_[MAX_SECTION] = {};
  bool selected_ = false;
};

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_LD_CONFIG_H
