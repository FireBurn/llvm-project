//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __memrchr_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__memrchr_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void *, __memrchr_chk,
                   (const void *s, int c, size_t n, size_t s_len)) {
  fortify::check_access("memrchr: prevented read past end of buffer", n, s_len);
  const auto *bytes = static_cast<const unsigned char *>(s);
  for (; n != 0; --n)
    if (bytes[n - 1] == static_cast<unsigned char>(c))
      return const_cast<unsigned char *>(bytes + n - 1);
  return nullptr;
}

} // namespace LIBC_NAMESPACE_DECL
