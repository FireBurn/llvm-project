//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the relocations the loader applies to itself
///
//===----------------------------------------------------------------------===//

#include "hdr/elf_macros.h"
#include "hdr/link_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/elf/relocation.h"
#include "src/__support/elf/self_relocate.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::elf::RELATIVE_RELOC;
using LIBC_NAMESPACE::elf::self_relocate;

static constexpr size_t WORDS = 200;
static constexpr size_t WORD = sizeof(ElfW(Addr));
static constexpr size_t BITS = 8 * WORD - 1;

// Every word holds its own index plus 1000, which is what it would hold as a
// link time address.
static void fill(ElfW(Addr) (&image)[WORDS]) {
  for (size_t i = 0; i < WORDS; ++i)
    image[i] = 1000 + i;
}

// An address in the dynamic section, which holds link time addresses.
static ElfW(Addr) linked_at(const void *where, ElfW(Addr) bias) {
  return reinterpret_cast<ElfW(Addr)>(where) - bias;
}

TEST(LlvmLibcElfSelfRelocateTest, PackedRelocations) {
  ElfW(Addr) image[WORDS];
  fill(image);
  const ElfW(Addr) bias = reinterpret_cast<ElfW(Addr)>(image);

  const ElfW(Addr) table[] = {
      3 * WORD,         // word 3
      (0b10110 << 1) | 1, // words 5, 6 and 8
      70 * WORD,        // word 70
      (0b101 << 1) | 1, // words 71 and 73
      (0b101 << 1) | 1, // the same, one bitmap further on
  };
  const ElfW(Dyn) dynamic[] = {
      {DT_RELR, {linked_at(table, bias)}},
      {DT_RELRSZ, {sizeof(table)}},
      {DT_NULL, {0}},
  };
  self_relocate(dynamic, bias);

  bool relocated[WORDS] = {};
  const size_t expected[] = {3, 5, 6, 8, 70, 71, 73, 71 + BITS, 73 + BITS};
  for (size_t i : expected)
    relocated[i] = true;
  for (size_t i = 0; i < WORDS; ++i)
    EXPECT_EQ(image[i], ElfW(Addr)(1000 + i + (relocated[i] ? bias : 0)));
}

TEST(LlvmLibcElfSelfRelocateTest, TheLastBitOfABitmap) {
  ElfW(Addr) image[WORDS];
  fill(image);
  const ElfW(Addr) bias = reinterpret_cast<ElfW(Addr)>(image);

  const ElfW(Addr) table[] = {0, (ElfW(Addr)(1) << BITS) | 1};
  const ElfW(Dyn) dynamic[] = {
      {DT_RELRSZ, {sizeof(table)}},
      {DT_RELR, {linked_at(table, bias)}},
      {DT_NULL, {0}},
  };
  self_relocate(dynamic, bias);
  for (size_t i = 0; i < WORDS; ++i)
    EXPECT_EQ(image[i],
              ElfW(Addr)(1000 + i + (i == 0 || i == BITS ? bias : 0)));
}

TEST(LlvmLibcElfSelfRelocateTest, BothForms) {
  ElfW(Addr) image[WORDS];
  fill(image);
  const ElfW(Addr) bias = reinterpret_cast<ElfW(Addr)>(image);

  const ElfW(Rela) rela[] = {{7 * WORD, RELATIVE_RELOC, 5}};
  const ElfW(Addr) table[] = {2 * WORD};
  const ElfW(Dyn) dynamic[] = {
      {DT_RELA, {linked_at(rela, bias)}},
      {DT_RELASZ, {sizeof(rela)}},
      {DT_RELR, {linked_at(table, bias)}},
      {DT_RELRSZ, {sizeof(table)}},
      {DT_NULL, {0}},
  };
  self_relocate(dynamic, bias);
  EXPECT_EQ(image[2], ElfW(Addr)(1002 + bias));
  EXPECT_EQ(image[7], ElfW(Addr)(bias + 5));
  EXPECT_EQ(image[3], ElfW(Addr)(1003));
}

TEST(LlvmLibcElfSelfRelocateTest, NoRelocationsChangeNothing) {
  ElfW(Addr) image[WORDS];
  fill(image);
  const ElfW(Dyn) dynamic[] = {{DT_NULL, {0}}};
  self_relocate(dynamic, reinterpret_cast<ElfW(Addr)>(image));
  for (size_t i = 0; i < WORDS; ++i)
    EXPECT_EQ(image[i], ElfW(Addr)(1000 + i));
}
