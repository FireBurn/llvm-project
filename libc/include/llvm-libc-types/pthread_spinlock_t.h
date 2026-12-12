//===-- Definition of pthread_spinlock_t type -----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_PTHREAD_SPINLOCK_T_H
#define LLVM_LIBC_TYPES_PTHREAD_SPINLOCK_T_H

#if defined(__ANDROID__)
// bionic's definition: the type is part of C++ names in Android's binaries.
typedef struct {
  long __private;
} pthread_spinlock_t;
#else
// The thread id of the holder, or zero when free. glibc's type is an int.
#ifdef __ANDROID__
typedef long pthread_spinlock_t; // bionic's size
#else
typedef int pthread_spinlock_t;
#endif
#endif

#endif // LLVM_LIBC_TYPES_PTHREAD_SPINLOCK_T_H
