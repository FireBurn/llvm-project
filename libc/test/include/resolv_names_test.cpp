//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the reserved names <resolv.h> declares
///
//===----------------------------------------------------------------------===//

#include "include/resolv.h"
#include "src/__support/CPP/type_traits.h"
#include "test/UnitTest/Test.h"

namespace cpp = LIBC_NAMESPACE::cpp;

// A configure script that finds one of these exported has the program call it,
// so each has to be declared as well.
static_assert(
    cpp::is_same_v<decltype(&__b64_ntop), int (*)(const unsigned char *, size_t,
                                                  char *, size_t) noexcept>);
static_assert(cpp::is_same_v<decltype(&b64_ntop), decltype(&__b64_ntop)>);
static_assert(
    cpp::is_same_v<decltype(&__b64_pton),
                   int (*)(const char *, unsigned char *, size_t) noexcept>);
static_assert(cpp::is_same_v<decltype(&b64_pton), decltype(&__b64_pton)>);
#ifndef __ANDROID__
static_assert(cpp::is_same_v<decltype(&__res_init), int (*)() noexcept>);
static_assert(cpp::is_same_v<decltype(&res_init), decltype(&__res_init)>);
#endif

TEST(LlvmLibcResolvNamesTest, ReservedNamesAreDeclared) {
  // This passes if it compiles.
}
