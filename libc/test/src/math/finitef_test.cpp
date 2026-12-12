//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for finitef.
///
//===----------------------------------------------------------------------===//

#include "src/__support/FPUtil/FPBits.h"
#include "src/math/finitef.h"
#include "test/UnitTest/Test.h"

using FPBits = LIBC_NAMESPACE::fputil::FPBits<float>;

TEST(LlvmLibcFinitefTest, SpecialNumbers) {
  EXPECT_NE(LIBC_NAMESPACE::finitef(FPBits::zero().get_val()), 0);
  EXPECT_NE(LIBC_NAMESPACE::finitef(FPBits::min_subnormal().get_val()), 0);
  EXPECT_NE(LIBC_NAMESPACE::finitef(FPBits::max_normal().get_val()), 0);
  EXPECT_EQ(LIBC_NAMESPACE::finitef(FPBits::inf().get_val()), 0);
  EXPECT_EQ(LIBC_NAMESPACE::finitef(FPBits::quiet_nan().get_val()), 0);
}
