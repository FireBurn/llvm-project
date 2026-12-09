//===-- Implementation of __strlen_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strlen_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strlen_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(size_t, __strlen_chk, (const char *s, size_t s_len)) {
  return fortify::checked_length(s, s_len);
}

} // namespace LIBC_NAMESPACE_DECL
