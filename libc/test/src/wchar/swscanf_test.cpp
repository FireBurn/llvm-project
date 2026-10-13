//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for swscanf
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/func/free.h"
#include "hdr/stdio_macros.h" // For EOF
#include "hdr/types/wchar_t.h"
#include "src/wchar/swscanf.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"
#include "test/UnitTest/Utf8Locale.h"

using LlvmLibcSwscanfTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;

TEST_F(LlvmLibcSwscanfTest, Numbers) {
  int i = 0;
  double d = 0;
  int n = 0;
  ASSERT_EQ(
      LIBC_NAMESPACE::swscanf(L"  42 -1.5e1 tail", L"%d %lf%n", &i, &d, &n), 2);
  ASSERT_EQ(i, 42);
  ASSERT_TRUE(d == -15.0);
  ASSERT_EQ(n, 11);
}

TEST_F(LlvmLibcSwscanfTest, Strings) {
  wchar_t wide[16];
  char narrow[16];
  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"word \u00e9x", L"%ls %s", wide, narrow),
            2);
  ASSERT_EQ(wide[0], L'w');
  ASSERT_EQ(wide[3], L'd');
  ASSERT_EQ(wide[4], L'\0');
  ASSERT_EQ(narrow[0], '\xc3');
  ASSERT_EQ(narrow[1], '\xa9');
  ASSERT_EQ(narrow[2], 'x');
}

TEST_F(LlvmLibcSwscanfTest, EndOfInput) {
  int i = 0;
  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"", L"%d", &i), EOF);
  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"x", L"%d", &i), 0);
}

TEST_F(LlvmLibcSwscanfTest, TheFormatMayHoldAnyCharacter) {
  int i = 0;
  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"\u00e97", L"\u00e9%d", &i), 1);
  EXPECT_EQ(i, 7);
  EXPECT_EQ(LIBC_NAMESPACE::swscanf(L"\u00e87", L"\u00e9%d", &i), 0);
}

TEST_F(LlvmLibcSwscanfTest, WidthsAndPositionsCountCharacters) {
  int n = 0;
  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"\u00e91", L"%*ls%n", &n), 0);
  EXPECT_EQ(n, 2);

  wchar_t wide[4];
  char narrow[8];
  ASSERT_EQ(
      LIBC_NAMESPACE::swscanf(L"\u20ac\u00e9xy", L"%2ls%1s", wide, narrow), 2);
  EXPECT_EQ(wide[0], wchar_t(0x20ac));
  EXPECT_EQ(wide[1], wchar_t(0xe9));
  EXPECT_EQ(wide[2], L'\0');
  EXPECT_STREQ(narrow, "x");

  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"\u20ac\u00e9", L"%2lc", wide), 1);
  EXPECT_EQ(wide[1], wchar_t(0xe9));
}

TEST_F(LlvmLibcSwscanfTest, SetsHoldAnyCharacter) {
  wchar_t wide[8];
  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"\u00e9\u00ffa\u0100",
                                    L"%l[a\u00e0-\u00ff]", wide),
            1);
  EXPECT_EQ(wide[1], wchar_t(0xff));
  EXPECT_EQ(wide[2], L'a');
  EXPECT_EQ(wide[3], L'\0');

  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"ab-]\u00e9", L"%l[^\u00e9]", wide), 1);
  EXPECT_EQ(wide[3], L']');
  EXPECT_EQ(wide[4], L'\0');

  ASSERT_EQ(LIBC_NAMESPACE::swscanf(L"]-x", L"%l[]-]", wide), 1);
  EXPECT_EQ(wide[1], L'-');
  EXPECT_EQ(wide[2], L'\0');
}

TEST_F(LlvmLibcSwscanfTest, Allocates) {
  wchar_t *wide = nullptr;
  char *narrow = nullptr;
  ASSERT_EQ(
      LIBC_NAMESPACE::swscanf(L"\u20acuro price", L"%mls %ms", &wide, &narrow),
      2);
  EXPECT_EQ(wide[0], wchar_t(0x20ac));
  EXPECT_EQ(wide[4], L'\0');
  EXPECT_STREQ(narrow, "price");
  ::free(wide);
  ::free(narrow);
}
