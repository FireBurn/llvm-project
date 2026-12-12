//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __memchr_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__memchr_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void *, __memchr_chk,
                   (const void *s, int c, size_t n, size_t s_len)) {
  fortify::check_access("memchr: prevented read past end of buffer", n, s_len);
  return internal::find_first_character(static_cast<const unsigned char *>(s),
                                        static_cast<unsigned char>(c), n);
}

} // namespace LIBC_NAMESPACE_DECL
