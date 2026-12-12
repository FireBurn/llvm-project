//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for basename, libgen.h first.
///
//===----------------------------------------------------------------------===//

// <libgen.h> redirects the name, and <string.h> leaves its own declaration out
// when that has happened.
#include "include/libgen.h"
#include "test/UnitTest/Test.h"

#include "include/string.h"

TEST(LlvmLibcLibgenFirstBasenameTest, SelectsThePosixFunction) {
#ifdef __ANDROID__
  // bionic has the one function, which takes a const path.
  char *(*function)(const char *) noexcept = basename;
  EXPECT_TRUE(function != nullptr);
#else
  char *(*function)(char *) noexcept = basename;
  EXPECT_TRUE(function == __xpg_basename);
#endif
}
