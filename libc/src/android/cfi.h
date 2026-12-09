//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Cross-library control flow integrity checks.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID_CFI_H
#define LLVM_LIBC_SRC_ANDROID_CFI_H

#include "hdr/stdint_proxy.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace cfi {

// What code built with -fsanitize-cfi-cross-dso asks before an indirect call
// that leaves its own object: hands `target` to the __cfi_check of the object
// it is in. An object without one was built without CFI and is allowed. An
// address in no loaded object aborts.
void slowpath(uint64_t call_site_type, void *target, void *diag_data);

} // namespace cfi
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID_CFI_H
