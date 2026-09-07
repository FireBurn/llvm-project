//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of hstrerror
///
//===----------------------------------------------------------------------===//

#include "src/netdb/hstrerror.h"

#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/hstrerror_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(const char *, hstrerror, (int err_num)) {
  return internal::hstrerror_impl(err_num);
}

} // namespace LIBC_NAMESPACE_DECL
