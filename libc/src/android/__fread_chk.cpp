//===-- Implementation of __fread_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __fread_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__fread_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/stdio/fread.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(size_t, __fread_chk,
                   (void *buf, size_t size, size_t count, ::FILE *stream,
                    size_t buf_len)) {
  size_t total;
  // On overflow the underlying call reports the error itself.
  if (!__builtin_mul_overflow(size, count, &total))
    fortify::check_access("fread: prevented write past end of buffer", total,
                          buf_len);
  return LIBC_NAMESPACE::fread(buf, size, count, stream);
}

} // namespace LIBC_NAMESPACE_DECL
