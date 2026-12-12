//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for lgammaf_r.
///
//===----------------------------------------------------------------------===//

#include "src/math/lgammaf_r.h"
#include "test/UnitTest/FPMatcher.h"
#include "test/UnitTest/Test.h"

TEST(LlvmLibcLgammafRTest, ValueAndSign) {
  int sign = 0;
  EXPECT_FP_EQ(0.0f, LIBC_NAMESPACE::lgammaf_r(1.0f, &sign));
  EXPECT_EQ(sign, 1);
  // gamma(5) is 24
  EXPECT_FP_EQ(0x1.96ca78p+1f, LIBC_NAMESPACE::lgammaf_r(5.0f, &sign));
  EXPECT_EQ(sign, 1);
  // gamma(-0.5) is -2 sqrt(pi)
  EXPECT_FP_EQ(0x1.43f89ap+0f, LIBC_NAMESPACE::lgammaf_r(-0.5f, &sign));
  EXPECT_EQ(sign, -1);
}
