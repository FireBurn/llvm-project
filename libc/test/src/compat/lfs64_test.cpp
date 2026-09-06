//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests for the large file names
///
//===----------------------------------------------------------------------===//

#include "hdr/fcntl_macros.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/DIR.h"
#include "hdr/types/FILE.h"
#include "hdr/types/off_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/CPP/scope.h"
#include "src/compat/lfs64.h"
#include "src/dirent/closedir.h"
#include "src/dirent/opendir.h"
#include "src/stdio/fclose.h"
#include "src/stdio/fputs.h"
#include "src/unistd/close.h"
#include "src/unistd/unlink.h"
#include "src/unistd/write.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/ErrnoSetterMatcher.h"
#include "test/UnitTest/Test.h"

// The headers define the names as macros. This removes the macros, so that the
// tests call the functions.
#include "src/compat/lfs64_undef.h"

using LlvmLibcLfs64Test = LIBC_NAMESPACE::testing::ErrnoCheckingTest;
using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Succeeds;

TEST_F(LlvmLibcLfs64Test, Descriptor) {
  auto path = libc_make_test_file_path("compat_lfs64.test");
  int fd = LIBC_NAMESPACE::open64(path, O_CREAT | O_RDWR | O_TRUNC, 0644);
  ASSERT_GT(fd, 0);
  LIBC_NAMESPACE::cpp::scope_exit cleanup([&] {
    ASSERT_THAT(LIBC_NAMESPACE::close(fd), Succeeds(0));
    ASSERT_THAT(LIBC_NAMESPACE::unlink(path), Succeeds(0));
  });
  ASSERT_THAT(LIBC_NAMESPACE::write(fd, "0123456789", 10),
              Succeeds(ssize_t(10)));

  struct stat from_fd;
  ASSERT_THAT(LIBC_NAMESPACE::fstat64(fd, &from_fd), Succeeds(0));
  ASSERT_EQ(from_fd.st_size, off_t(10));
  struct stat from_path;
  ASSERT_THAT(LIBC_NAMESPACE::stat64(path, &from_path), Succeeds(0));
  ASSERT_EQ(from_path.st_ino, from_fd.st_ino);

  ASSERT_THAT(LIBC_NAMESPACE::lseek64(fd, 4, SEEK_SET), Succeeds(off_t(4)));
  ASSERT_THAT(LIBC_NAMESPACE::lseek64(fd, 0, SEEK_END), Succeeds(off_t(10)));
}

TEST_F(LlvmLibcLfs64Test, Directory) {
  DIR *dir = LIBC_NAMESPACE::opendir(".");
  ASSERT_TRUE(dir != nullptr);
  LIBC_NAMESPACE::cpp::scope_exit cleanup(
      [&] { ASSERT_THAT(LIBC_NAMESPACE::closedir(dir), Succeeds(0)); });
  // A directory always has an entry for itself.
  ASSERT_TRUE(LIBC_NAMESPACE::readdir64(dir) != nullptr);
  ASSERT_ERRNO_SUCCESS();
}

TEST_F(LlvmLibcLfs64Test, Stream) {
  auto path = libc_make_test_file_path("compat_lfs64_stream.test");
  ::FILE *stream = LIBC_NAMESPACE::fopen64(path, "w");
  ASSERT_TRUE(stream != nullptr);
  LIBC_NAMESPACE::cpp::scope_exit cleanup([&] {
    ASSERT_THAT(LIBC_NAMESPACE::fclose(stream), Succeeds(0));
    ASSERT_THAT(LIBC_NAMESPACE::unlink(path), Succeeds(0));
  });
  ASSERT_GE(LIBC_NAMESPACE::fputs("0123456789", stream), 0);
  ASSERT_THAT(LIBC_NAMESPACE::fseeko64(stream, 4, SEEK_SET), Succeeds(0));
  ASSERT_THAT(LIBC_NAMESPACE::ftello64(stream), Succeeds(off_t(4)));
}
