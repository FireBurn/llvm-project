//===-- Definition of macros from fenv.h ----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_FENV_MACROS_H
#define LLVM_LIBC_MACROS_FENV_MACROS_H

#if defined(__x86_64__) || defined(__i386__)
// The bits the x87 status word and MXCSR use, as glibc has them. The denormal
// operand exception is not one C knows, so it is left out of FE_ALL_EXCEPT.
#ifdef __ANDROID__ // bionic's values
#define FE_INVALID 1
#else
#define FE_INVALID 0x1
#endif
#define __FE_DENORM 0x2
#ifdef __ANDROID__ // bionic's values
#define FE_DIVBYZERO 2
#define FE_OVERFLOW 4
#define FE_UNDERFLOW 8
#define FE_INEXACT 16
#define FE_ALL_EXCEPT 159
#else
#define FE_DIVBYZERO 0x4
#define FE_OVERFLOW 0x8
#define FE_UNDERFLOW 0x10
#define FE_INEXACT 0x20
#define FE_ALL_EXCEPT                                                          \
  (FE_DIVBYZERO | FE_INEXACT | FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW)
#endif
#else
#ifdef __ANDROID__ // bionic's values
#define FE_DIVBYZERO 2
#define FE_INEXACT 16
#define FE_INVALID 1
#define FE_OVERFLOW 4
#define FE_UNDERFLOW 8
#else
#define FE_DIVBYZERO 0x1
#define FE_INEXACT 0x2
#define FE_INVALID 0x4
#define FE_OVERFLOW 0x8
#define FE_UNDERFLOW 0x10
#endif
#define FE_DENORM 0x20
#ifdef __ANDROID__ // bionic's values
#define FE_ALL_EXCEPT 159
#else
#define FE_ALL_EXCEPT                                                          \
  (FE_DIVBYZERO | FE_INEXACT | FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW |       \
   FE_DENORM)
#endif
#endif

#ifdef __ANDROID__ // bionic's values
#define FE_DOWNWARD 2
#else
#define FE_DOWNWARD 0x400
#endif
#define FE_TONEAREST 0
#ifdef __ANDROID__ // bionic's values
#define FE_TOWARDZERO 3
#define FE_UPWARD 1
#else
#define FE_TOWARDZERO 0xC00
#define FE_UPWARD 0x800
#endif

#if defined(__ANDROID__) && !defined(LIBC_FULL_BUILD)
// bionic's is the address of an object, which Android's binaries import. It
// holds the default environment, so it is also just an environment to set.
#include "../llvm-libc-types/fenv_t.h"
#ifdef __cplusplus
extern "C" const fenv_t __fe_dfl_env;
#else
extern const fenv_t __fe_dfl_env;
#endif
#define FE_DFL_ENV (&__fe_dfl_env)
#else
#define FE_DFL_ENV ((fenv_t *)-1)
#endif

#endif // LLVM_LIBC_MACROS_FENV_MACROS_H
