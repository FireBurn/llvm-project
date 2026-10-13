//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of vswscanf
///
//===----------------------------------------------------------------------===//

#include "src/wchar/vswscanf.h"

#include "hdr/stdio_macros.h"
#include "hdr/types/wchar_t.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/wchar/vswscanf_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, vswscanf,
                   (const wchar_t *__restrict buffer,
                    const wchar_t *__restrict format, va_list vlist)) {
  auto result = internal::vswscanf_impl(buffer, format, vlist);
  if (!result) {
    libc_errno = result.error();
    return EOF;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
