//===-- Definition of the type FILE ---------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_FILE_H
#define LLVM_LIBC_TYPES_FILE_H

#ifdef __ANDROID__
// C++ names carry the tag, so it has to be the one in Android's binaries.
typedef struct __sFILE FILE;
#else
typedef struct FILE FILE;
#endif

#endif // LLVM_LIBC_TYPES_FILE_H
