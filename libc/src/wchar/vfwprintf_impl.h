//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of vfwprintf that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_WCHAR_VFWPRINTF_IMPL_H
#define LLVM_LIBC_SRC_WCHAR_VFWPRINTF_IMPL_H

#include "hdr/types/FILE.h"
#include "hdr/types/wchar_t.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <stdarg.h>

namespace LIBC_NAMESPACE_DECL {
namespace internal {
ErrorOr<int> vfwprintf_impl(::FILE *__restrict stream,
                            const wchar_t *__restrict format, va_list vlist);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_WCHAR_VFWPRINTF_IMPL_H
