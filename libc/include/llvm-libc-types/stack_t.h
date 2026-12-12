//===-- Definition of stack_t type ----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_STACK_T_H
#define LLVM_LIBC_TYPES_STACK_T_H

#include "size_t.h"

#ifdef __ANDROID__
// C++ names carry the tag, so it has to be the one in Android's binaries.
typedef struct sigaltstack {
#else
typedef struct {
#endif
  // The order of the fields declared here should match the kernel definition
  // of stack_t in order for the SYS_sigaltstack syscall to work correctly.
  void *ss_sp;
  int ss_flags;
  size_t ss_size;
} stack_t;

#endif // LLVM_LIBC_TYPES_STACK_T_H
