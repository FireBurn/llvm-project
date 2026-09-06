//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Macros defined in string.h header file
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_STRING_MACROS_H
#define LLVM_LIBC_MACROS_STRING_MACROS_H

// A copy of a string on the stack, which goes away when the calling function
// returns. Both are statement expressions, so they are only available where
// the compiler has that extension.
#if defined(__GNUC__) || defined(__clang__)

#define strdupa(s)                                                             \
  (__extension__({                                                             \
    const char *__old = (s);                                                   \
    __SIZE_TYPE__ __len = strlen(__old) + 1;                                   \
    char *__new = (char *)__builtin_alloca(__len);                             \
    (char *)memcpy(__new, __old, __len);                                       \
  }))

// At most `n` bytes of it, always terminated.
#define strndupa(s, n)                                                         \
  (__extension__({                                                             \
    const char *__old = (s);                                                   \
    __SIZE_TYPE__ __len = strnlen(__old, (n));                                 \
    char *__new = (char *)__builtin_alloca(__len + 1);                         \
    __new[__len] = '\0';                                                       \
    (char *)memcpy(__new, __old, __len);                                       \
  }))

#endif // defined(__GNUC__) || defined(__clang__)

#endif // LLVM_LIBC_MACROS_STRING_MACROS_H
