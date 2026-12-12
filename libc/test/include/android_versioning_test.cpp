//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the availability macros sys/cdefs.h defines on Android.
///
//===----------------------------------------------------------------------===//

#ifndef __ANDROID__
#define __ANDROID__ 1
#endif

#include "include/sys/cdefs.h"
#include "test/UnitTest/Test.h"

#include <stddef.h>

// The marks mean what they mean with bionic, as the headers of other Android
// libraries rely on it. These are all within reach of any level built for.
__BEGIN_DECLS
int introduced_early(void) __INTRODUCED_IN(21);
int introduced_early(void) { return 1; }
int introduced_in_32_bit(void) __INTRODUCED_IN_32(30);
int introduced_in_32_bit(void) { return 2; }
__END_DECLS

TEST(LlvmLibcAndroidVersioningTest, GuardsFollowTheMinimumLevel) {
  EXPECT_TRUE(__BIONIC_AVAILABILITY_GUARD(21));
  EXPECT_FALSE(__BIONIC_AVAILABILITY_GUARD(10000));
}

TEST(LlvmLibcAndroidVersioningTest, ApiLevelMacrosComeWithCdefs) {
  EXPECT_EQ(__ANDROID_API_FUTURE__, 10000);
  EXPECT_EQ(__ANDROID_API_V__, 35);
  // The level being built for, which the compiler says.
  EXPECT_EQ(__ANDROID_API__, __ANDROID_MIN_SDK_VERSION__);
}

static int ignores_its_argument(int value __unused) { return 5; }

TEST(LlvmLibcAndroidVersioningTest, UnusedAttributeIsDefined) {
  EXPECT_EQ(ignores_its_argument(1), 5);
}

TEST(LlvmLibcAndroidVersioningTest, MarkedDeclarationsAreUsable) {
  EXPECT_EQ(introduced_early(), 1);
  EXPECT_EQ(introduced_in_32_bit(), 2);
}
