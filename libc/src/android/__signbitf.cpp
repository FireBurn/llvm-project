//===-- Implementation of __signbitf --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// bionic's function form of the signbit macro.
///
//===----------------------------------------------------------------------===//

#include "src/android/__signbitf.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __signbitf, (float x)) { return __builtin_signbit(x); }

} // namespace LIBC_NAMESPACE_DECL
