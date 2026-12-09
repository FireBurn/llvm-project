//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for strerrordesc_np.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "src/string/strerrordesc_np.h"
#include "test/UnitTest/Test.h"

TEST(LlvmLibcStrerrordescNpTest, DescribesTheError) {
  ASSERT_STREQ(LIBC_NAMESPACE::strerrordesc_np(EPERM),
               "Operation not permitted");
  ASSERT_STREQ(LIBC_NAMESPACE::strerrordesc_np(ENOENT),
               "No such file or directory");
  ASSERT_STREQ(LIBC_NAMESPACE::strerrordesc_np(0), "Success");
}

TEST(LlvmLibcStrerrordescNpTest, NothingForAnUnknownError) {
  ASSERT_TRUE(LIBC_NAMESPACE::strerrordesc_np(12345) == nullptr);
  ASSERT_TRUE(LIBC_NAMESPACE::strerrordesc_np(-1) == nullptr);
}
