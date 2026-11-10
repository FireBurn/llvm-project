//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The canonical form of a domain name in text
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ARPA_NAMESER_CANONICAL_NAME_H
#define LLVM_LIBC_SRC_ARPA_NAMESER_CANONICAL_NAME_H

#include "hdr/types/size_t.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Writes the name with one dot at its end, unless that dot is escaped. Returns
// false if there is no room for it.
LIBC_INLINE bool canonical_name(const char *src, char *dst, size_t dstsiz) {
  if (src == nullptr || dst == nullptr)
    return false;
  size_t n = 0;
  while (src[n] != '\0')
    ++n;
  if (n + 2 > dstsiz)
    return false;
  for (size_t i = 0; i < n; ++i)
    dst[i] = src[i];
  size_t slashes = 0;
  if (n > 0)
    for (size_t i = n - 1; i > 0 && src[i - 1] == '\\'; --i)
      ++slashes;
  if (n == 0 || src[n - 1] != '.' || slashes % 2 != 0)
    dst[n++] = '.';
  dst[n] = '\0';
  return true;
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ARPA_NAMESER_CANONICAL_NAME_H
