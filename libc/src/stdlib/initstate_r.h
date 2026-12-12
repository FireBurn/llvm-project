//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for initstate_r.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDLIB_INITSTATE_R_H
#define LLVM_LIBC_SRC_STDLIB_INITSTATE_R_H

#include "hdr/types/size_t.h"
#include "hdr/types/struct_random_data.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

int initstate_r(unsigned int seed, char *__restrict state, size_t size,
                struct random_data *__restrict buf);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDLIB_INITSTATE_R_H
