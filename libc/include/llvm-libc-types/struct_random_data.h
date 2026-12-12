//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of type struct random_data.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_STRUCT_RANDOM_DATA_H
#define LLVM_LIBC_TYPES_STRUCT_RANDOM_DATA_H

#include "../llvm-libc-macros/stdint-macros.h"

// The state the reentrant random functions keep for a generator. The layout
// is the one glibc has, since programs built for it allocate this themselves.
struct random_data {
  int32_t *fptr;
  int32_t *rptr;
  int32_t *state;
  int rand_type;
  int rand_deg;
  int rand_sep;
  int32_t *end_ptr;
};

#endif // LLVM_LIBC_TYPES_STRUCT_RANDOM_DATA_H
