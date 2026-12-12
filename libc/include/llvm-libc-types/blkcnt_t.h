//===-- Definition of blkcnt_t type ---------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_BLKCNT_T_H
#define LLVM_LIBC_TYPES_BLKCNT_T_H

#ifdef __ANDROID__
typedef __UINTPTR_TYPE__ blkcnt_t; // bionic's
#else
typedef __INTPTR_TYPE__ blkcnt_t;
#endif

#endif // LLVM_LIBC_TYPES_BLKCNT_T_H
