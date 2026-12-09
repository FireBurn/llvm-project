//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fgets and fgets_unlocked
///
//===----------------------------------------------------------------------===//

#include "src/stdio/generic/fgets_unlocked_impl.h"

#include "src/__support/File/file.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

ErrorOr<char *> fgets_unlocked_impl(char *__restrict str, int count,
                                    ::FILE *__restrict raw_stream) {
  if (count < 1)
    return nullptr;

  unsigned char c = '\0';
  auto stream = reinterpret_cast<LIBC_NAMESPACE::File *__restrict>(raw_stream);

  // i is an int because it's frequently compared to count, which is also int.
  int i = 0;
  for (; i < (count - 1) && c != '\n'; ++i) {
    auto result = stream->read_unlocked(&c, 1);
    if (result.has_error())
      return Error(result.error);
    if (result.value != 1)
      break;
    str[i] = static_cast<char>(c);
  }

  // If the requested read size makes no sense, an error occurred, or no bytes
  // were read due to an EOF, then return nullptr and don't write the null byte.
  if (stream->error_unlocked() || (i == 0 && stream->iseof_unlocked()))
    return nullptr;

  str[i] = '\0';
  return str;
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL
