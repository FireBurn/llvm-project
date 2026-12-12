//===-- Implementation of __stpncpy_chk ---*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/android/__stpncpy_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/string/stpncpy.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __stpncpy_chk,
                   (char *dst, const char *src, size_t n, size_t dst_len)) {
  fortify::check_access("stpncpy: prevented write past end of buffer", n,
                        dst_len);
  return LIBC_NAMESPACE::stpncpy(dst, src, n);
}

} // namespace LIBC_NAMESPACE_DECL
