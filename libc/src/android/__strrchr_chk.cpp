//===-- Implementation of __strrchr_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strrchr_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strrchr_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __strrchr_chk,
                   (const char *p, int ch, size_t s_len)) {
  for (const char *last = nullptr;; ++p, --s_len) {
    if (s_len == 0)
      fortify::fail("strrchr: prevented read past end of buffer");
    if (*p == static_cast<char>(ch))
      last = p;
    if (*p == '\0')
      return const_cast<char *>(last);
  }
}

} // namespace LIBC_NAMESPACE_DECL
