//===-- Definition of type jmp_buf ----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_JMP_BUF_H
#define LLVM_LIBC_TYPES_JMP_BUF_H

#if defined(__ANDROID__) && defined(__aarch64__)
// bionic's definition: the type is part of C++ names in Android's binaries.
#include "__jmp_buf.h"
typedef long jmp_buf[32];
#else
#include "__jmp_buf.h"

typedef __jmp_buf jmp_buf[1];
#endif

#endif // LLVM_LIBC_TYPES_JMP_BUF_H
