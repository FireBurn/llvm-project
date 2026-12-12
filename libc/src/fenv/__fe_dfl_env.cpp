//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of __fe_dfl_env.
///
//===----------------------------------------------------------------------===//

#include "src/fenv/__fe_dfl_env.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// All zero, which on AArch64 is to round to nearest with no traps and no
// exceptions raised. Only Android asks for it.
LLVM_LIBC_VARIABLE(const fenv_t, __fe_dfl_env) = {};

} // namespace LIBC_NAMESPACE_DECL
