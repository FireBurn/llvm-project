//===-- Definition of the type tss_t --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_TSS_T_H
#define LLVM_LIBC_TYPES_TSS_T_H

#ifdef __ANDROID__
typedef int tss_t; // bionic's
#else
typedef unsigned int tss_t;
#endif

#endif // LLVM_LIBC_TYPES_TSS_T_H
