//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for scandirat.
///
//===----------------------------------------------------------------------===//

#include "hdr/fcntl_macros.h"
#include "hdr/func/free.h"
#include "hdr/types/struct_dirent.h"
#include "src/dirent/scandirat.h"
#include "src/fcntl/open.h"
#include "src/unistd/close.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/ErrnoSetterMatcher.h"
#include "test/UnitTest/Test.h"

using LlvmLibcScandiratTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;
using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Fails;

TEST_F(LlvmLibcScandiratTest, ScansRelativeToADescriptor) {
  int root = LIBC_NAMESPACE::open("/", O_RDONLY | O_DIRECTORY);
  ASSERT_GE(root, 0);
  struct dirent **entries = nullptr;
  // /proc/self has a "status" file wherever these tests run.
  int count = LIBC_NAMESPACE::scandirat(
      root, "proc/self", &entries,
      [](const struct dirent *e) -> int { return e->d_name[0] == 's'; },
      nullptr);
  ASSERT_GT(count, 0);
  for (int i = 0; i < count; ++i)
    ::free(entries[i]);
  ::free(entries);
  ASSERT_EQ(LIBC_NAMESPACE::close(root), 0);
}

TEST_F(LlvmLibcScandiratTest, BadDescriptor) {
  struct dirent **entries = nullptr;
  ASSERT_THAT(LIBC_NAMESPACE::scandirat(-1, "proc", &entries, nullptr, nullptr),
              Fails(EBADF));
  ASSERT_EQ(entries, static_cast<struct dirent **>(nullptr));
}
