//===-- Implementation header for random_r
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDLIB_RANDOM_R_H
#define LLVM_LIBC_SRC_STDLIB_RANDOM_R_H

#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_random_data.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

int random_r(struct random_data *__restrict buf, int32_t *__restrict result);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDLIB_RANDOM_R_H
