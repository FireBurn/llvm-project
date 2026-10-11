//===-- Implementation header of vfscanf ------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDIO_BAREMETAL_VFPRINTF_INTERNAL_H
#define LLVM_LIBC_SRC_STDIO_BAREMETAL_VFPRINTF_INTERNAL_H

#include "hdr/stdio_macros.h" // for EOF.
#include "hdr/types/FILE.h"
#include "src/__support/CPP/limits.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/OSUtil/io.h"
#include "src/__support/arg_list.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/stdio/baremetal/file_internal.h"
#include "src/stdio/scanf_core/reader.h"
#include "src/stdio/scanf_core/scanf_main.h"

namespace LIBC_NAMESPACE_DECL {

namespace internal {

class StreamReader : public scanf_core::Reader<StreamReader> {
  ::FILE *stream;
  bool eof = false;

public:
  LIBC_INLINE StreamReader(::FILE *stream) : stream(stream) {}

  LIBC_INLINE char getc() {
    char c;
    auto result = read_internal(&c, 1, stream);
    if (result != 1) {
      eof = true;
      return '\0';
    }
    return c;
  }
  LIBC_INLINE bool at_end() const { return eof; }
  LIBC_INLINE void ungetc(int c) { (void)ungetc_internal(c, stream); }
};

} // namespace internal

LIBC_INLINE ErrorOr<int> vfscanf_internal(::FILE *__restrict stream,
                                          const char *__restrict format,
                                          internal::ArgList &args) {
  internal::StreamReader reader(stream);
  // This is done to avoid including stdio.h in the internals. On most systems
  // EOF is -1, so this will be transformed into just "return retval".
  auto retval = scanf_core::scanf_main(&reader, format, args);
  if (retval.has_value() && retval.value() == 0)
    return EOF;
  return retval;
}

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDIO_BAREMETAL_VFPRINTF_INTERNAL_H
