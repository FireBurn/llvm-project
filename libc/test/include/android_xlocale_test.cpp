//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that xlocale.h, which bionic provides and code written for Android
/// includes, gives locale_t.
///
//===----------------------------------------------------------------------===//

#include "test/UnitTest/Test.h"

#include "include/xlocale.h"

TEST(LlvmLibcAndroidXlocaleTest, GivesLocaleT) {
  locale_t locale = nullptr;
  EXPECT_TRUE(locale == nullptr);
}
