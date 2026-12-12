//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for zip entry lookup.
///
//===----------------------------------------------------------------------===//

#include "src/__support/elf/zip_entry.h"

#include "hdr/fcntl_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/write.h"
#include "src/unistd/unlink.h"
#include "test/UnitTest/Test.h"

static constexpr size_t PAGE = 4096;

namespace {

// An archive with one entry, "a/b", whose contents start at the second page.
struct Archive {
  unsigned char bytes[PAGE + 128] = {};
  size_t size = 0;

  void put16(size_t at, unsigned value) {
    bytes[at] = static_cast<unsigned char>(value);
    bytes[at + 1] = static_cast<unsigned char>(value >> 8);
  }
  void put32(size_t at, unsigned value) {
    put16(at, value & 0xffff);
    put16(at + 2, value >> 16);
  }
  void name(size_t at) {
    bytes[at] = 'a';
    bytes[at + 1] = '/';
    bytes[at + 2] = 'b';
  }

  Archive(unsigned method, unsigned shift) {
    const size_t data = PAGE + shift;
    put32(0, 0x04034b50);
    put16(26, 3);
    put16(28, static_cast<unsigned>(data - 33));
    name(30);
    const size_t central = data + 4;
    put32(central, 0x02014b50);
    put16(central + 10, method);
    put16(central + 28, 3);
    put32(central + 42, 0);
    name(central + 46);
    const size_t end = central + 49;
    put32(end, 0x06054b50);
    put16(end + 10, 1);
    put32(end + 16, static_cast<unsigned>(central));
    // A comment, which the end record has to be found behind.
    put16(end + 20, 5);
    size = end + 22 + 5;
  }
};

class LlvmLibcZipEntryTest : public LIBC_NAMESPACE::testing::Test {
public:
  int open_archive(const Archive &archive) {
    auto fd = LIBC_NAMESPACE::linux_syscalls::open(
        "zip_entry_test.zip", O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (!fd.has_value())
      return -1;
    auto n = LIBC_NAMESPACE::linux_syscalls::write(fd.value(), archive.bytes,
                                                   archive.size);
    if (!n.has_value() || static_cast<size_t>(n.value()) != archive.size)
      return -1;
    return fd.value();
  }
  void done(int fd) {
    LIBC_NAMESPACE::linux_syscalls::close(fd);
    LIBC_NAMESPACE::unlink("zip_entry_test.zip");
  }
};

TEST_F(LlvmLibcZipEntryTest, FindsStoredAlignedEntry) {
  const int fd = open_archive(Archive(/*method=*/0, /*shift=*/0));
  ASSERT_GE(fd, 0);
  auto found = LIBC_NAMESPACE::elf::find_zip_entry(fd, "a/b", PAGE);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(static_cast<size_t>(found.value()), PAGE);
  EXPECT_FALSE(
      LIBC_NAMESPACE::elf::find_zip_entry(fd, "a/c", PAGE).has_value());
  EXPECT_FALSE(
      LIBC_NAMESPACE::elf::find_zip_entry(fd, "a/bb", PAGE).has_value());
  done(fd);
}

TEST_F(LlvmLibcZipEntryTest, RefusesCompressedEntry) {
  const int fd = open_archive(Archive(/*method=*/8, /*shift=*/0));
  ASSERT_GE(fd, 0);
  EXPECT_FALSE(
      LIBC_NAMESPACE::elf::find_zip_entry(fd, "a/b", PAGE).has_value());
  done(fd);
}

TEST_F(LlvmLibcZipEntryTest, RefusesUnalignedEntry) {
  const int fd = open_archive(Archive(/*method=*/0, /*shift=*/4));
  ASSERT_GE(fd, 0);
  EXPECT_FALSE(
      LIBC_NAMESPACE::elf::find_zip_entry(fd, "a/b", PAGE).has_value());
  done(fd);
}

TEST(LlvmLibcZipSeparatorTest, Splits) {
  const char *path = "/x/y.apk!/lib/z.so";
  EXPECT_EQ(LIBC_NAMESPACE::elf::zip_separator(path), path + 8);
  EXPECT_TRUE(LIBC_NAMESPACE::elf::zip_separator("/x/a!b/z.so") == nullptr);
}

} // anonymous namespace
