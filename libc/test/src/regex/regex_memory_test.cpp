//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that a search of a long text needs little memory. They are apart from
/// the others because the allocator of the tests has 1 MiB and never reuses it.
///
//===----------------------------------------------------------------------===//

#include "hdr/regex_macros.h"
#include "hdr/types/regex_t.h"
#include "hdr/types/regmatch_t.h"
#include "hdr/types/size_t.h"
#include "src/regex/regcomp.h"
#include "src/regex/regexec.h"
#include "src/regex/regfree.h"
#include "test/UnitTest/Test.h"

static int match_result(const char *pattern, const char *text) {
  regex_t re;
  if (LIBC_NAMESPACE::regcomp(&re, pattern, REG_EXTENDED) != 0)
    return REG_BADPAT;
  regmatch_t whole;
  const int rc = LIBC_NAMESPACE::regexec(&re, text, 1, &whole, 0);
  LIBC_NAMESPACE::regfree(&re);
  return rc;
}

TEST(LlvmLibcRegexTest, SearchesALongText) {
  static char text[2000001];
  for (size_t i = 0; i < sizeof(text) - 1; ++i)
    text[i] = "ab"[i % 2];
  EXPECT_EQ(match_result("(aa|bb)", text), REG_NOMATCH);
  EXPECT_EQ(match_result("(a|b)\\1", text), REG_NOMATCH);
  text[sizeof(text) - 2] = 'a';
  EXPECT_EQ(match_result("(aa|bb)", text), 0);
}
