//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Macros for POSIX glob.h.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_GLOB_MACROS_H
#define LLVM_LIBC_MACROS_GLOB_MACROS_H

// Flags for the third argument of glob.
#ifdef __ANDROID__ // bionic's values
#define GLOB_ERR 4
#define GLOB_MARK 8
#define GLOB_NOSORT 32
#define GLOB_DOOFFS 2
#else
#define GLOB_ERR (1 << 0)
#define GLOB_MARK (1 << 1)
#define GLOB_NOSORT (1 << 2)
#define GLOB_DOOFFS (1 << 3)
#endif
#define GLOB_NOCHECK (1 << 4)
#ifdef __ANDROID__ // bionic's values
#define GLOB_APPEND 1
#define GLOB_NOESCAPE 8192
#else
#define GLOB_APPEND (1 << 5)
#define GLOB_NOESCAPE (1 << 6)
#endif

// The flags past what POSIX names.
#define GLOB_MAGCHAR (1 << 8)
#ifdef __ANDROID__ // bionic's values
#define GLOB_ALTDIRFUNC 64
#define GLOB_BRACE 128
#define GLOB_NOMAGIC 512
#define GLOB_TILDE 2048
// Not in bionic, so in bits that it does not use.
#define GLOB_PERIOD (1 << 16)
#define GLOB_ONLYDIR (1 << 17)
#define GLOB_TILDE_CHECK (1 << 18)
#else
#define GLOB_PERIOD (1 << 7)
#define GLOB_ALTDIRFUNC (1 << 9)
#define GLOB_BRACE (1 << 10)
#define GLOB_NOMAGIC (1 << 11)
#define GLOB_TILDE (1 << 12)
#define GLOB_ONLYDIR (1 << 13)
#define GLOB_TILDE_CHECK (1 << 14)
#endif

// Return values.
#ifdef __ANDROID__ // bionic's values
#define GLOB_NOSPACE (-1)
#define GLOB_ABORTED (-2)
#define GLOB_NOMATCH (-3)
#define GLOB_NOSYS (-4)
#else
#define GLOB_NOSPACE 1
#define GLOB_ABORTED 2
#define GLOB_NOMATCH 3
#define GLOB_NOSYS 4
#endif
#define GLOB_ABEND GLOB_ABORTED

#endif // LLVM_LIBC_MACROS_GLOB_MACROS_H
