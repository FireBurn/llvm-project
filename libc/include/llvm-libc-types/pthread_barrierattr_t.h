//===-- Definition of pthread_barrierattr_t type --------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_PTHREAD_BARRIERATTR_T_H
#define LLVM_LIBC_TYPES_PTHREAD_BARRIERATTR_T_H

#if defined(__ANDROID__)
// bionic's definition: the type is part of C++ names in Android's binaries.
typedef int pthread_barrierattr_t;
#else
typedef struct {
  int pshared;
} pthread_barrierattr_t;
#endif

#endif // LLVM_LIBC_TYPES_PTHREAD_BARRIERATTR_T_H
