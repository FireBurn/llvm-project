//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for finite.
///
//===----------------------------------------------------------------------===//

#include "src/__support/FPUtil/FPBits.h"
#include "src/math/finite.h"
#include "test/UnitTest/Test.h"

using FPBits = LIBC_NAMESPACE::fputil::FPBits<double>;

TEST(LlvmLibcFiniteTest, SpecialNumbers) {
  EXPECT_NE(LIBC_NAMESPACE::finite(FPBits::zero().get_val()), 0);
  EXPECT_NE(LIBC_NAMESPACE::finite(FPBits::min_subnormal().get_val()), 0);
  EXPECT_NE(LIBC_NAMESPACE::finite(FPBits::max_normal().get_val()), 0);
  EXPECT_EQ(LIBC_NAMESPACE::finite(FPBits::inf().get_val()), 0);
  EXPECT_EQ(LIBC_NAMESPACE::finite(FPBits::quiet_nan().get_val()), 0);
}
