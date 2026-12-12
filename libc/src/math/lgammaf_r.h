//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for lgammaf_r.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_MATH_LGAMMAF_R_H
#define LLVM_LIBC_SRC_MATH_LGAMMAF_R_H

#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

float lgammaf_r(float x, int *signp);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_MATH_LGAMMAF_R_H
