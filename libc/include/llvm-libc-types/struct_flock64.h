//===-- Definition of type struct flock64 ---------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_STRUCT_FLOCK64_H
#define LLVM_LIBC_TYPES_STRUCT_FLOCK64_H

#include "off64_t.h"
#include "pid_t.h"

#include <stdint.h>

// <linux/fcntl.h> defines the same struct flock64. A program that includes it
// first, as Mesa and others do, would see a redefinition, so libc defers to it
// then.
// Android's copy of that header includes <bits/flock64.h> instead of defining
// it, and that one says so.
#if !defined(_ASM_GENERIC_FCNTL_H) || defined(__LLVM_LIBC_BITS_FLOCK)
struct flock64 {
  int16_t l_type;
  int16_t l_whence;
  off64_t l_start;
  off64_t l_len;
  pid_t l_pid;
};
#endif // _ASM_GENERIC_FCNTL_H

#endif // LLVM_LIBC_TYPES_STRUCT_FLOCK64_H
