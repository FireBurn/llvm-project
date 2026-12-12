//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The default floating point environment.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_FENV___FE_DFL_ENV_H
#define LLVM_LIBC_SRC_FENV___FE_DFL_ENV_H

#include "hdr/types/fenv_t.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

extern const fenv_t __fe_dfl_env;

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_FENV___FE_DFL_ENV_H
