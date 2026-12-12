//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The marks Android's headers put on a declaration to say which API level
/// introduced, deprecated or removed it. This C library's own declarations
/// carry none, as it has everything at every level, but the NDK headers of
/// other libraries use these names and depend on what they expand to.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_ANDROID_VERSIONING_MACROS_H
#define LLVM_LIBC_MACROS_ANDROID_VERSIONING_MACROS_H

#ifndef __BIONIC_AVAILABILITY
#ifdef __ANDROID_UNAVAILABLE_SYMBOLS_ARE_WEAK__
// A symbol newer than the minimum SDK is referenced weakly, and the caller
// tests for it with __builtin_available before using it.
#define __BIONIC_AVAILABILITY(__what, ...)                                     \
  __attribute__((__availability__(android, __what __VA_OPT__(, ) __VA_ARGS__)))
#define __BIONIC_AVAILABILITY_GUARD(api_level) 1
#else
// Otherwise using such a symbol is an error, and it is not declared at all.
#define __BIONIC_AVAILABILITY(__what, ...)                                     \
  __attribute__((                                                              \
      __availability__(android, strict, __what __VA_OPT__(, ) __VA_ARGS__)))
#define __BIONIC_AVAILABILITY_GUARD(api_level)                                 \
  (__ANDROID_MIN_SDK_VERSION__ >= (api_level))
#endif
#endif // __BIONIC_AVAILABILITY

#ifndef __INTRODUCED_IN
#define __INTRODUCED_IN(api_level) __BIONIC_AVAILABILITY(introduced = api_level)
#endif
#ifndef __DEPRECATED_IN
#define __DEPRECATED_IN(api_level, msg)                                        \
  __BIONIC_AVAILABILITY(deprecated = api_level, message = msg)
#endif
#ifndef __REMOVED_IN
#define __REMOVED_IN(api_level, msg)                                           \
  __BIONIC_AVAILABILITY(obsoleted = api_level, message = msg)
#endif

// An annotation may appear only once, so each of these is empty on the other
// width.
#ifdef __LP64__
#define __INTRODUCED_IN_32(api_level)
#define __INTRODUCED_IN_64(api_level)                                          \
  __BIONIC_AVAILABILITY(introduced = api_level)
#else
#define __INTRODUCED_IN_32(api_level)                                          \
  __BIONIC_AVAILABILITY(introduced = api_level)
#define __INTRODUCED_IN_64(api_level)
#endif

#endif // LLVM_LIBC_MACROS_ANDROID_VERSIONING_MACROS_H
