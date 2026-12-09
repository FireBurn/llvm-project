//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Macros for POSIX fnmatch.h.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_FNMATCH_MACROS_H
#define LLVM_LIBC_MACROS_FNMATCH_MACROS_H

#define FNM_NOMATCH 1

#ifdef __ANDROID__ // bionic's values
#define FNM_PATHNAME 2
#define FNM_NOESCAPE 1
#else
#define FNM_PATHNAME (1 << 0)
#define FNM_NOESCAPE (1 << 1)
#endif
#define FNM_PERIOD (1 << 2)
#define FNM_CASEFOLD (1 << 4)
#define FNM_IGNORECASE FNM_CASEFOLD

// GNU extensions. FNM_LEADING_DIR stops at a '/' once the pattern has
// matched, and FNM_EXTMATCH accepts the ksh style !(...) and @(...) forms.
#ifdef __ANDROID__ // bionic's values
#define FNM_FILE_NAME 2
#else
#define FNM_FILE_NAME FNM_PATHNAME
#endif
#define FNM_LEADING_DIR (1 << 3)
#define FNM_EXTMATCH (1 << 5)

#endif // LLVM_LIBC_MACROS_FNMATCH_MACROS_H
