//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Death tests for dirname.
///
//===----------------------------------------------------------------------===//

#include "src/libgen/dirname.h"
#include "test/UnitTest/Test.h"

// bionic answers from a buffer the caller may write to.
#ifndef __ANDROID__
TEST(LlvmLibcDirnameTest, ModifyReturnValue) {
  char *r = LIBC_NAMESPACE::dirname(nullptr);
  ASSERT_DEATH([r]() { r[0] = 'a'; }, WITH_SIGNAL(-1));
}
#endif // __ANDROID__
