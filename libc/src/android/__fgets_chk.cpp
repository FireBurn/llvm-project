//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __fgets_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__fgets_chk.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/stdio/fgets.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __fgets_chk,
                   (char *dst, int size, ::FILE *stream, size_t dst_len)) {
  if (size < 0)
    fortify::fail("fgets: negative buffer size");
  fortify::check_access("fgets: prevented write past end of buffer",
                        static_cast<size_t>(size), dst_len);
  return LIBC_NAMESPACE::fgets(dst, size, stream);
}

} // namespace LIBC_NAMESPACE_DECL
