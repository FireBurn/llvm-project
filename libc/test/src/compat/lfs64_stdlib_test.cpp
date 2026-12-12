//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the temporary file names of large file support.
///
//===----------------------------------------------------------------------===//

#include "hdr/fcntl_macros.h"
#include "hdr/unistd_macros.h"
#include "src/compat/lfs64.h"
#include "src/string/strdup.h"
#include "src/string/strlen.h"
#include "src/unistd/access.h"
#include "src/unistd/close.h"
#include "src/unistd/unlink.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

using LlvmLibcLfs64StdlibTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;

// Whether the X's of the template were replaced. One of them may have been
// replaced with an X.
static bool filled_in(const char *tmpl, size_t suffix) {
  size_t end = LIBC_NAMESPACE::strlen(tmpl) - suffix;
  size_t left = 0;
  for (size_t i = end - 6; i < end; ++i)
    if (tmpl[i] == 'X')
      ++left;
  return left <= 1;
}

TEST_F(LlvmLibcLfs64StdlibTest, Mkstemp64) {
  char *tmpl = LIBC_NAMESPACE::strdup(libc_make_test_file_path("tmp64_XXXXXX"));
  int fd = LIBC_NAMESPACE::mkstemp64(tmpl);
  ASSERT_GE(fd, 0);
  EXPECT_TRUE(filled_in(tmpl, 0));
  EXPECT_EQ(LIBC_NAMESPACE::access(tmpl, F_OK), 0);
  LIBC_NAMESPACE::close(fd);
  LIBC_NAMESPACE::unlink(tmpl);
  ::free(tmpl);
}

TEST_F(LlvmLibcLfs64StdlibTest, Mkostemp64) {
  char *tmpl =
      LIBC_NAMESPACE::strdup(libc_make_test_file_path("tmpo64_XXXXXX"));
  int fd = LIBC_NAMESPACE::mkostemp64(tmpl, O_CLOEXEC);
  ASSERT_GE(fd, 0);
  EXPECT_TRUE(filled_in(tmpl, 0));
  LIBC_NAMESPACE::close(fd);
  LIBC_NAMESPACE::unlink(tmpl);
  ::free(tmpl);
}

TEST_F(LlvmLibcLfs64StdlibTest, Mkstemps64KeepsTheSuffix) {
  char *tmpl =
      LIBC_NAMESPACE::strdup(libc_make_test_file_path("tmps64_XXXXXX.txt"));
  int fd = LIBC_NAMESPACE::mkstemps64(tmpl, 4);
  ASSERT_GE(fd, 0);
  EXPECT_TRUE(filled_in(tmpl, 4));
  EXPECT_EQ(tmpl[LIBC_NAMESPACE::strlen(tmpl) - 4], '.');
  LIBC_NAMESPACE::close(fd);
  LIBC_NAMESPACE::unlink(tmpl);
  ::free(tmpl);
}

TEST_F(LlvmLibcLfs64StdlibTest, Mkostemps64KeepsTheSuffix) {
  char *tmpl =
      LIBC_NAMESPACE::strdup(libc_make_test_file_path("tmpos64_XXXXXX.log"));
  int fd = LIBC_NAMESPACE::mkostemps64(tmpl, 4, O_CLOEXEC);
  ASSERT_GE(fd, 0);
  EXPECT_TRUE(filled_in(tmpl, 4));
  LIBC_NAMESPACE::close(fd);
  LIBC_NAMESPACE::unlink(tmpl);
  ::free(tmpl);
}
