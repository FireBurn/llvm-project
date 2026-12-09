//===-- Implementation of __strchr_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strchr_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strchr_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __strchr_chk,
                   (const char *p, int ch, size_t s_len)) {
  for (;; ++p, --s_len) {
    if (s_len == 0)
      fortify::fail("strchr: prevented read past end of buffer");
    if (*p == static_cast<char>(ch))
      return const_cast<char *>(p);
    if (*p == '\0')
      return nullptr;
  }
}

} // namespace LIBC_NAMESPACE_DECL
