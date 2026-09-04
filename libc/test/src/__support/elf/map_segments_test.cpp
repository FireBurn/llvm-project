//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for PT_LOAD segment mapping
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/write.h"
#include "src/__support/c_string.h"
#include "src/__support/elf/elf_types.h"
#include "src/__support/elf/map_segments.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::elf::map_segments;
using LIBC_NAMESPACE::elf::MappedModule;
using LIBC_NAMESPACE::elf::unmap_module;

static constexpr size_t PAGE = 4096;

// Two pages of distinguishable bytes, so a wrongly computed file offset shows
// up as the wrong page rather than as a crash.
static constexpr unsigned char FIRST_BYTE = 0xaa;
static constexpr unsigned char SECOND_BYTE = 0xbb;

// Under Bazel the working directory is not writable, so the framework says
// where a test may put files.
static LIBC_NAMESPACE::CString path() {
  return libc_make_test_file_path("map_segments.bin");
}

static int write_backing_file() {
  auto fd = LIBC_NAMESPACE::linux_syscalls::open(
      path(), O_CREAT | O_TRUNC | O_WRONLY, 0600);
  if (!fd.has_value())
    return -1;
  static unsigned char page[PAGE];
  for (size_t i = 0; i < PAGE; ++i)
    page[i] = FIRST_BYTE;
  LIBC_NAMESPACE::linux_syscalls::write(fd.value(), page, PAGE);
  for (size_t i = 0; i < PAGE; ++i)
    page[i] = SECOND_BYTE;
  LIBC_NAMESPACE::linux_syscalls::write(fd.value(), page, PAGE);
  LIBC_NAMESPACE::linux_syscalls::close(fd.value());

  auto rd = LIBC_NAMESPACE::linux_syscalls::open(path(), O_RDONLY, 0);
  return rd.has_value() ? rd.value() : -1;
}

static ElfW(Phdr)
    load(ElfW(Addr) vaddr, ElfW(Off) offset, LIBC_NAMESPACE::elf::Xword filesz,
         LIBC_NAMESPACE::elf::Xword memsz, ElfW(Word) flags) {
  ElfW(Phdr) p{};
  p.p_type = PT_LOAD;
  p.p_vaddr = vaddr;
  p.p_offset = offset;
  p.p_filesz = filesz;
  p.p_memsz = memsz;
  p.p_flags = flags;
  p.p_align = PAGE;
  return p;
}

TEST(LlvmLibcElfMapSegmentsTest, RejectsModuleWithNoLoadSegments) {
  ElfW(Phdr) phdrs[1]{};
  phdrs[0].p_type = PT_DYNAMIC;
  auto result = map_segments(-1, phdrs, 1, PAGE, path());
  EXPECT_FALSE(result.has_value());
}

TEST(LlvmLibcElfMapSegmentsTest, RejectsSegmentsThatDoNotFit) {
  // Past the end of the address space, which would wrap to a small module.
  ElfW(Phdr) wraps[] = {load(0, 0, 0, PAGE, PF_R),
                        load(~ElfW(Addr)(0) - PAGE + 1, 0, 0, PAGE, PF_R)};
  auto result = map_segments(-1, wraps, 2, PAGE, path());
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), ENOEXEC);

  // More in the file than in memory.
  ElfW(Phdr) longer[] = {load(0, 0, 2 * PAGE, PAGE, PF_R)};
  result = map_segments(-1, longer, 1, PAGE, path());
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), ENOEXEC);

  // An alignment which is not a power of two.
  ElfW(Phdr) crooked[] = {load(0, 0, 0, PAGE, PF_R)};
  crooked[0].p_align = 3 * PAGE;
  result = map_segments(-1, crooked, 1, PAGE, path());
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error(), ENOEXEC);
}

TEST(LlvmLibcElfMapSegmentsTest, AlignsBeyondAPage) {
  constexpr size_t ALIGNMENT = 512 * PAGE;
  // The first segment is not at a multiple of the alignment, so neither may
  // the start of the module be.
  ElfW(Phdr) phdrs[] = {load(PAGE, 0, 0, PAGE, PF_R | PF_W),
                        load(ALIGNMENT, 0, 0, PAGE, PF_R | PF_W)};
  phdrs[1].p_align = ALIGNMENT;
  auto result = map_segments(-1, phdrs, 2, PAGE, path());
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(static_cast<size_t>(result->load_bias % ALIGNMENT), size_t(0));
  auto *data = reinterpret_cast<unsigned char *>(result->load_bias + ALIGNMENT);
  data[0] = 1;
  EXPECT_EQ(data[0], static_cast<unsigned char>(1));
  LIBC_NAMESPACE::elf::unmap_module(result.value());
}

TEST(LlvmLibcElfMapSegmentsTest, MapsSegmentsAndZeroesBss) {
  int fd = write_backing_file();
  ASSERT_GE(fd, 0);

  // Page 0 read only from file offset 0, page 1 read write from offset PAGE
  // with a second page of .bss behind it.
  ElfW(Phdr) phdrs[] = {
      load(0, 0, PAGE, PAGE, PF_R),
      load(PAGE, PAGE, PAGE, 2 * PAGE, PF_R | PF_W),
  };

  auto result = map_segments(fd, phdrs, 2, PAGE, path());
  LIBC_NAMESPACE::linux_syscalls::close(fd);
  ASSERT_TRUE(result.has_value());

  MappedModule module = result.value();
  ASSERT_TRUE(module.reservation != nullptr);
  // Three pages: one read only, one read write, one .bss, plus the page the
  // name is kept in.
  EXPECT_EQ(module.reservation_size, size_t(4 * PAGE));
  ASSERT_TRUE(module.name != nullptr);
  EXPECT_STREQ(module.name, static_cast<const char *>(path()));

  const unsigned char *base =
      reinterpret_cast<const unsigned char *>(module.load_bias);
  // File backed contents landed on the right pages.
  EXPECT_EQ(base[0], FIRST_BYTE);
  EXPECT_EQ(base[PAGE - 1], FIRST_BYTE);
  EXPECT_EQ(base[PAGE], SECOND_BYTE);
  EXPECT_EQ(base[2 * PAGE - 1], SECOND_BYTE);
  // The .bss page is zero, not a repeat of the file.
  EXPECT_EQ(base[2 * PAGE], static_cast<unsigned char>(0));
  EXPECT_EQ(base[3 * PAGE - 1], static_cast<unsigned char>(0));

  unmap_module(module);
}

TEST(LlvmLibcElfMapSegmentsTest, PartialPageBssIsZeroed) {
  int fd = write_backing_file();
  ASSERT_GE(fd, 0);

  // filesz stops halfway through the page, so the rest of that page still
  // holds file bytes and has to be cleared.
  ElfW(Phdr) phdrs[] = {load(0, 0, PAGE / 2, PAGE, PF_R | PF_W)};

  auto result = map_segments(fd, phdrs, 1, PAGE, path());
  LIBC_NAMESPACE::linux_syscalls::close(fd);
  ASSERT_TRUE(result.has_value());

  MappedModule module = result.value();
  const unsigned char *base =
      reinterpret_cast<const unsigned char *>(module.load_bias);
  EXPECT_EQ(base[0], FIRST_BYTE);
  EXPECT_EQ(base[PAGE / 2 - 1], FIRST_BYTE);
  EXPECT_EQ(base[PAGE / 2], static_cast<unsigned char>(0));
  EXPECT_EQ(base[PAGE - 1], static_cast<unsigned char>(0));

  unmap_module(module);
}

TEST(LlvmLibcElfMapSegmentsTest, ASegmentWithNothingInTheFileStillGetsMemory) {
  // A segment whose file size is zero is all .bss. Rounding up from where the
  // file part ended would skip the page its first byte falls in and leave it
  // with no memory at all, which is a write to an unmapped address the first
  // time anything touches it.
  ElfW(Phdr) headers[2] = {};
  // Something file backed, ending part way into a page.
  headers[0].p_type = PT_LOAD;
  headers[0].p_flags = PF_R | PF_W;
  headers[0].p_offset = 0;
  headers[0].p_vaddr = 0;
  headers[0].p_filesz = 64;
  headers[0].p_memsz = 64;
  headers[0].p_align = PAGE;
  // And a segment of nothing but memory, in a page of its own.
  headers[1].p_type = PT_LOAD;
  headers[1].p_flags = PF_R | PF_W;
  headers[1].p_offset = 64;
  headers[1].p_vaddr = 2 * PAGE + 16;
  headers[1].p_filesz = 0;
  headers[1].p_memsz = 32;
  headers[1].p_align = PAGE;

  auto fd = LIBC_NAMESPACE::linux_syscalls::open(path(), O_RDONLY, 0);
  ASSERT_TRUE(fd.has_value());
  auto mapped = map_segments(fd.value(), headers, 2, PAGE, path());
  LIBC_NAMESPACE::linux_syscalls::close(fd.value());
  ASSERT_TRUE(mapped.has_value());

  // The whole of the second segment can be written to and reads back what was
  // written, which it could not if it had never been mapped.
  auto *bss = reinterpret_cast<unsigned char *>(mapped.value().load_bias +
                                                headers[1].p_vaddr);
  for (size_t i = 0; i < headers[1].p_memsz; ++i)
    ASSERT_EQ(bss[i], static_cast<unsigned char>(0));
  for (size_t i = 0; i < headers[1].p_memsz; ++i)
    bss[i] = static_cast<unsigned char>(i + 1);
  for (size_t i = 0; i < headers[1].p_memsz; ++i)
    ASSERT_EQ(bss[i], static_cast<unsigned char>(i + 1));

  unmap_module(mapped.value());
}

TEST(LlvmLibcElfMapSegmentsTest, KeepsACopyOfTheName) {
  int fd = write_backing_file();
  ASSERT_GE(fd, 0);
  ElfW(Phdr) phdrs[] = {load(0, 0, PAGE, PAGE, PF_R)};

  // A caller is free to reuse the buffer it passed in as soon as the call
  // returns, so what the module reports has to be somewhere else.
  char path[4096];
  const LIBC_NAMESPACE::CString original = ::path();
  const char *from = original;
  size_t length = 0;
  while (from[length] != '\0' && length + 1 < sizeof(path)) {
    path[length] = from[length];
    ++length;
  }
  path[length] = '\0';

  auto result = map_segments(fd, phdrs, 1, PAGE, path);
  LIBC_NAMESPACE::linux_syscalls::close(fd);
  ASSERT_TRUE(result.has_value());

  MappedModule module = result.value();
  ASSERT_TRUE(module.name != nullptr);
  EXPECT_TRUE(module.name != path);
  for (size_t i = 0; i < sizeof(path); ++i)
    path[i] = 'x';
  EXPECT_STREQ(module.name, from);

  unmap_module(module);
}

TEST(LlvmLibcElfMapSegmentsTest, LeavesAModuleUnnamedRatherThanTruncateIt) {
  int fd = write_backing_file();
  ASSERT_GE(fd, 0);
  ElfW(Phdr) phdrs[] = {load(0, 0, PAGE, PAGE, PF_R)};

  char path[PAGE + 1];
  for (size_t i = 0; i < PAGE; ++i)
    path[i] = 'a';
  path[PAGE] = '\0';

  auto result = map_segments(fd, phdrs, 1, PAGE, path);
  LIBC_NAMESPACE::linux_syscalls::close(fd);
  ASSERT_TRUE(result.has_value());

  MappedModule module = result.value();
  EXPECT_TRUE(module.name == nullptr);

  unmap_module(module);
}
