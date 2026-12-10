//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the glibc character tables of a locale object.
///
//===----------------------------------------------------------------------===//

#include "hdr/locale_macros.h"
#include "src/locale/newlocale.h"
#include "test/UnitTest/Test.h"

namespace {

// As much of glibc's struct __locale_struct as a libc++ built against it reads.
struct GlibcLocale {
  const void *categories[13];
  const unsigned short *ctype_b;
  const int *ctype_tolower;
  const int *ctype_toupper;
};

} // anonymous namespace

static constexpr unsigned short ALPHA = 1 << 10;
static constexpr unsigned short DIGIT = 1 << 11;
static constexpr unsigned short SPACE = 1 << 13;

TEST(LlvmLibcGlibcCtypeTest, TablesAreWhereGlibcHasThem) {
  const char *const names[] = {"C", "C.UTF-8"};
  for (const char *name : names) {
    locale_t loc = LIBC_NAMESPACE::newlocale(LC_ALL_MASK, name, nullptr);
    ASSERT_NE(loc, static_cast<locale_t>(nullptr));
    const auto *glibc = reinterpret_cast<const GlibcLocale *>(loc);

    EXPECT_NE(glibc->ctype_b['1'] & DIGIT, 0);
    EXPECT_EQ(glibc->ctype_b['1'] & (ALPHA | SPACE), 0);
    EXPECT_NE(glibc->ctype_b['a'] & ALPHA, 0);
    EXPECT_NE(glibc->ctype_b[' '] & SPACE, 0);
    EXPECT_EQ(static_cast<int>(glibc->ctype_b[-1]), 0);
    EXPECT_EQ(static_cast<int>(glibc->ctype_b[0xe9]), 0);

    EXPECT_EQ(glibc->ctype_tolower['A'], static_cast<int>('a'));
    EXPECT_EQ(glibc->ctype_toupper['a'], static_cast<int>('A'));
    EXPECT_EQ(glibc->ctype_tolower[-1], -1);
  }
}
