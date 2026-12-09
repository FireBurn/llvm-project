//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of the regoff_t type.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_REGOFF_T_H
#define LLVM_LIBC_TYPES_REGOFF_T_H

#ifdef __ANDROID__
typedef long regoff_t; // bionic's is ssize_t
#else
typedef int regoff_t;
#endif

#endif // LLVM_LIBC_TYPES_REGOFF_T_H
