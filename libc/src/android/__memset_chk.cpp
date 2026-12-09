//===----------------------------------------------------------------------===//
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
#include "hdr/stdint_proxy.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/memory_utils/inline_memset.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void *, __memset_chk,
                   (void *dst, int byte, size_t count, size_t dst_len)) {
  fortify::check_access("memset: prevented write past end of buffer", count,
                        dst_len);
  inline_memset(dst, static_cast<uint8_t>(byte), count);
  return dst;
}

} // namespace LIBC_NAMESPACE_DECL
