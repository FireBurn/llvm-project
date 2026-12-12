//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of lgammaf_r.
///
//===----------------------------------------------------------------------===//

#include "src/math/lgammaf_r.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/math/lgamma.h"

namespace LIBC_NAMESPACE_DECL {

// Computed to double precision and rounded to float.
LLVM_LIBC_FUNCTION(float, lgammaf_r, (float x, int *signp)) {
  return static_cast<float>(math::lgamma_r(static_cast<double>(x), signp));
}

} // namespace LIBC_NAMESPACE_DECL
