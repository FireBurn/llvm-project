//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for sharing PT_GNU_RELRO.
///
//===----------------------------------------------------------------------===//

#include "src/__support/elf/relro.h"

#include "hdr/fcntl_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/unistd/getpagesize.h"
#include "src/unistd/unlink.h"
#include "test/UnitTest/Test.h"

static char *map_pages(size_t length) {
  auto mapped = LIBC_NAMESPACE::linux_syscalls::mmap(
      nullptr, length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1,
      0);
  return mapped.has_value() ? static_cast<char *>(mapped.value()) : nullptr;
}

namespace {

TEST(LlvmLibcRelroTest, WrittenPagesAreSharedByWhoeverMatches) {
  const size_t page = static_cast<size_t>(LIBC_NAMESPACE::getpagesize());
  char *first = map_pages(3 * page);
  char *second = map_pages(3 * page);
  ASSERT_TRUE(first != nullptr && second != nullptr);
  for (size_t i = 0; i < 3 * page; ++i)
    first[i] = second[i] = static_cast<char>(i / page + 1);
  // The second process's middle page differs.
  second[page] = 9;

  ElfW(Phdr) phdr = {};
  phdr.p_type = PT_GNU_RELRO;
  phdr.p_vaddr = 0;
  // The last page is only partly covered, so is left alone.
  phdr.p_memsz = 2 * page + 16;

  auto fd = LIBC_NAMESPACE::linux_syscalls::open(
      "relro_test.bin", O_RDWR | O_CREAT | O_TRUNC, 0600);
  ASSERT_TRUE(fd.has_value());

  off_t written = 0;
  ASSERT_TRUE(LIBC_NAMESPACE::elf::write_relro(
      &phdr, 1, reinterpret_cast<ElfW(Addr)>(first), page, fd.value(),
      written));
  EXPECT_EQ(static_cast<size_t>(written), 2 * page);
  EXPECT_EQ(static_cast<int>(first[0]), 1);
  EXPECT_EQ(static_cast<int>(first[page]), 2);

  off_t used = 0;
  ASSERT_TRUE(LIBC_NAMESPACE::elf::use_relro(
      &phdr, 1, reinterpret_cast<ElfW(Addr)>(second), page, fd.value(), used));
  EXPECT_EQ(static_cast<size_t>(used), 2 * page);
  EXPECT_EQ(static_cast<int>(second[0]), 1);
  EXPECT_EQ(static_cast<int>(second[page]), 9);
  // The part which is not covered stays writable.
  second[2 * page] = 7;
  EXPECT_EQ(static_cast<int>(second[2 * page]), 7);

  LIBC_NAMESPACE::linux_syscalls::close(fd.value());
  LIBC_NAMESPACE::unlink("relro_test.bin");
  LIBC_NAMESPACE::linux_syscalls::munmap(first, 3 * page);
  LIBC_NAMESPACE::linux_syscalls::munmap(second, 3 * page);
}

} // anonymous namespace
