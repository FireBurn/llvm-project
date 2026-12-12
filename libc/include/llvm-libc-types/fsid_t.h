//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of fsid_t type.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_FSID_T_H
#define LLVM_LIBC_TYPES_FSID_T_H

#ifdef __ANDROID__
// C++ names carry the tag, so it has to be the one in Android's binaries.
typedef struct __fsid_t {
  int __val[2];
} fsid_t;
#else
typedef struct {
  int __val[2];
} fsid_t;
#endif

#endif // LLVM_LIBC_TYPES_FSID_T_H
