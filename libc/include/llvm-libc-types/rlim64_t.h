//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of rlim64_t type
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_RLIM64_T_H
#define LLVM_LIBC_TYPES_RLIM64_T_H

#ifdef __ANDROID__
typedef unsigned long long rlim64_t; // bionic's
#else
typedef __UINT64_TYPE__ rlim64_t;
#endif

#endif // LLVM_LIBC_TYPES_RLIM64_T_H
