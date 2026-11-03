//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sgetspent_r that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_SHADOW_SGETSPENT_R_IMPL_H
#define LLVM_LIBC_SRC_SHADOW_SGETSPENT_R_IMPL_H

#include "hdr/types/size_t.h"
#include "hdr/types/struct_spwd.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
int sgetspent_r_impl(const char *s, struct spwd *spbuf, char *buf,
                     size_t buflen, struct spwd **spbufp);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_SHADOW_SGETSPENT_R_IMPL_H
