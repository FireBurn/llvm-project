//===-- Implementation of __memset_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __memset_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__memset_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/memset.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void *, __memset_chk,
                   (void *dst, int byte, size_t count, size_t dst_len)) {
  fortify::check_access("memset: prevented write past end of buffer", count,
                        dst_len);
  return LIBC_NAMESPACE::memset(dst, byte, count);
}

} // namespace LIBC_NAMESPACE_DECL
