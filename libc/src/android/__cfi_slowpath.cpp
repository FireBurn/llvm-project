//===-- Implementation of __cfi_slowpath
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __cfi_slowpath.
///
//===----------------------------------------------------------------------===//

#include "src/android/__cfi_slowpath.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/cfi.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void, __cfi_slowpath,
                   (uint64_t call_site_type, void *target)) {
  cfi::slowpath(call_site_type, target, nullptr);
}

} // namespace LIBC_NAMESPACE_DECL
