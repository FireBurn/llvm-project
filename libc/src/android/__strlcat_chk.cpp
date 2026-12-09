//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __strlcat_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__strlcat_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/string_length.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(size_t, __strlcat_chk,
                   (char *dst, const char *src, size_t size, size_t dst_len)) {
  fortify::check_access("strlcat: prevented write past end of buffer", size,
                        dst_len);
  const size_t used = internal::strnlen(dst, size);
  if (used == size)
    return size + internal::string_length(src);
  return used + internal::strlcpy(dst + used, src, size - used);
}

} // namespace LIBC_NAMESPACE_DECL
