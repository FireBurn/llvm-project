//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __memmove_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__memmove_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/memory_utils/inline_memmove.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void *, __memmove_chk,
                   (void *dst, const void *src, size_t count, size_t dst_len)) {
  fortify::check_access("memmove: prevented write past end of buffer", count,
                        dst_len);
  inline_memmove(dst, src, count);
  return dst;
}

} // namespace LIBC_NAMESPACE_DECL
