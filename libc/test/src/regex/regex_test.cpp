//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the POSIX regular expression functions
///
//===----------------------------------------------------------------------===//

#include "hdr/regex_macros.h"
#include "hdr/types/regex_t.h"
#include "hdr/types/regmatch_t.h"
#include "src/regex/regcomp.h"
#include "src/regex/regexec.h"
#include "src/regex/regfree.h"
#include "test/UnitTest/Test.h"

// Compiles `pattern` and reports whether it matches `text`.
static bool matches(const char *pattern, const char *text,
                    int cflags = REG_EXTENDED, int eflags = 0) {
  regex_t re;
  if (LIBC_NAMESPACE::regcomp(&re, pattern, cflags) != 0)
    return false;
  int rc = LIBC_NAMESPACE::regexec(&re, text, 0, nullptr, eflags);
  LIBC_NAMESPACE::regfree(&re);
  return rc == 0;
}

static int match_result(const char *pattern, const char *text) {
  regex_t re;
  if (LIBC_NAMESPACE::regcomp(&re, pattern, REG_EXTENDED) != 0)
    return REG_BADPAT;
  regmatch_t whole;
  const int rc = LIBC_NAMESPACE::regexec(&re, text, 1, &whole, 0);
  LIBC_NAMESPACE::regfree(&re);
  return rc;
}

static int compile_error(const char *pattern, int cflags = REG_EXTENDED) {
  regex_t re;
  int rc = LIBC_NAMESPACE::regcomp(&re, pattern, cflags);
  if (rc == 0)
    LIBC_NAMESPACE::regfree(&re);
  return rc;
}

TEST(LlvmLibcRegexTest, Literals) {
  EXPECT_TRUE(matches("abc", "abc"));
  EXPECT_TRUE(matches("abc", "xxabcxx"));
  EXPECT_FALSE(matches("abc", "abd"));
  EXPECT_TRUE(matches("", "anything"));
}

TEST(LlvmLibcRegexTest, Anchors) {
  // This is the case the kernel's relocs tool depends on.
  EXPECT_TRUE(matches("^real_mode_seg$", "real_mode_seg"));
  EXPECT_FALSE(matches("^real_mode_seg$", "xreal_mode_seg"));
  EXPECT_FALSE(matches("^real_mode_seg$", "real_mode_segx"));
  EXPECT_TRUE(matches("^abc", "abcdef"));
  EXPECT_FALSE(matches("^abc", "xabcdef"));
  EXPECT_TRUE(matches("def$", "abcdef"));
  EXPECT_FALSE(matches("def$", "abcdefx"));
}

TEST(LlvmLibcRegexTest, AnyCharacter) {
  EXPECT_TRUE(matches("a.c", "abc"));
  EXPECT_TRUE(matches("a.c", "a c"));
  EXPECT_FALSE(matches("a.c", "ac"));
}

TEST(LlvmLibcRegexTest, Repetition) {
  EXPECT_TRUE(matches("ab*c", "ac"));
  EXPECT_TRUE(matches("ab*c", "abbbc"));
  EXPECT_FALSE(matches("ab+c", "ac"));
  EXPECT_TRUE(matches("ab+c", "abc"));
  EXPECT_TRUE(matches("ab?c", "ac"));
  EXPECT_TRUE(matches("ab?c", "abc"));
  EXPECT_FALSE(matches("ab?c", "abbc"));
}

TEST(LlvmLibcRegexTest, Bounds) {
  EXPECT_FALSE(matches("^a{2,3}$", "a"));
  EXPECT_TRUE(matches("^a{2,3}$", "aa"));
  EXPECT_TRUE(matches("^a{2,3}$", "aaa"));
  EXPECT_FALSE(matches("^a{2,3}$", "aaaa"));
  EXPECT_TRUE(matches("^a{2}$", "aa"));
  EXPECT_FALSE(matches("^a{2}$", "aaa"));
  EXPECT_TRUE(matches("^a{2,}$", "aaaaa"));
}

TEST(LlvmLibcRegexTest, Alternation) {
  EXPECT_TRUE(matches("^(cat|dog)$", "cat"));
  EXPECT_TRUE(matches("^(cat|dog)$", "dog"));
  EXPECT_FALSE(matches("^(cat|dog)$", "cow"));
  // The pattern shape the kernel's relocs tool actually uses.
  EXPECT_TRUE(matches("^(xen_irq_disable_direct_reloc$|"
                      "xen_save_fl_direct_reloc$)",
                      "xen_save_fl_direct_reloc"));
}

TEST(LlvmLibcRegexTest, BracketExpressions) {
  EXPECT_TRUE(matches("^[abc]$", "b"));
  EXPECT_FALSE(matches("^[abc]$", "d"));
  EXPECT_TRUE(matches("^[a-z]+$", "hello"));
  EXPECT_FALSE(matches("^[a-z]+$", "Hello"));
  EXPECT_TRUE(matches("^[^0-9]+$", "abc"));
  EXPECT_FALSE(matches("^[^0-9]+$", "ab3"));
  // A ']' first is a literal, and a '-' last is a literal.
  EXPECT_TRUE(matches("^[]]$", "]"));
  EXPECT_TRUE(matches("^[a-]$", "-"));
}

TEST(LlvmLibcRegexTest, NamedClasses) {
  EXPECT_TRUE(matches("^[[:digit:]]+$", "12345"));
  EXPECT_FALSE(matches("^[[:digit:]]+$", "12a45"));
  EXPECT_TRUE(matches("^[[:alpha:]]+$", "abcXYZ"));
  EXPECT_TRUE(matches("^[[:alnum:]_]+$", "a_1"));
  EXPECT_TRUE(matches("^[[:space:]]$", " "));
  EXPECT_TRUE(matches("^[[:xdigit:]]+$", "deadBEEF01"));
  EXPECT_FALSE(matches("^[[:xdigit:]]+$", "ghij"));
}

TEST(LlvmLibcRegexTest, CaseInsensitive) {
  EXPECT_TRUE(matches("^abc$", "ABC", REG_EXTENDED | REG_ICASE));
  EXPECT_FALSE(matches("^abc$", "ABC", REG_EXTENDED));
  EXPECT_TRUE(matches("^[a-z]+$", "AbC", REG_EXTENDED | REG_ICASE));
}

TEST(LlvmLibcRegexTest, BasicDialect) {
  // In a basic expression these are literals unless backslash escaped.
  EXPECT_TRUE(matches("a+b", "a+b", 0));
  EXPECT_TRUE(matches("a\\+", "aaa", 0));
  EXPECT_TRUE(matches("^(a)$", "(a)", 0));
  EXPECT_TRUE(matches("^\\(a\\)$", "a", 0));
  // But '*' is an operator in both.
  EXPECT_TRUE(matches("^ab*$", "abbb", 0));
}

TEST(LlvmLibcRegexTest, Subexpressions) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "^([a-z]+)-([0-9]+)$", REG_EXTENDED),
            0);
  EXPECT_EQ(re.re_nsub, size_t(2));
  regmatch_t m[3];
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "abc-123", 3, m, 0), 0);
  EXPECT_EQ(m[0].rm_so, regoff_t(0));
  EXPECT_EQ(m[0].rm_eo, regoff_t(7));
  EXPECT_EQ(m[1].rm_so, regoff_t(0));
  EXPECT_EQ(m[1].rm_eo, regoff_t(3));
  EXPECT_EQ(m[2].rm_so, regoff_t(4));
  EXPECT_EQ(m[2].rm_eo, regoff_t(7));
  LIBC_NAMESPACE::regfree(&re);
}

// In a basic expression '*' is ordinary at the start of a branch and '^' and
// '$' anchor only at its start and end.
TEST(LlvmLibcRegexTest, BasicDialectLiteralOperators) {
  EXPECT_TRUE(matches("*a", "*a", 0));
  EXPECT_TRUE(matches("**a", "**a", 0));
  EXPECT_TRUE(matches("^*ab", "*ab", 0));
  EXPECT_TRUE(matches("\\(*a\\)", "*a", 0));
  EXPECT_TRUE(matches("a^b", "a^b", 0));
  EXPECT_FALSE(matches("a^b", "ab", 0));
  EXPECT_TRUE(matches("a$b", "a$b", 0));
  EXPECT_TRUE(matches("a\\(b$\\)", "ab", 0));
  // The extended dialect anchors everywhere.
  EXPECT_FALSE(matches("a^b", "a^b"));
}

// A repetition over something that can match nothing still counts those
// empty iterations towards its minimum.
TEST(LlvmLibcRegexTest, EmptyIterationsCountTowardsTheMinimum) {
  EXPECT_TRUE(matches("^(a*)+$", ""));
  EXPECT_TRUE(matches("^(a*)+$", "aaa"));
  EXPECT_TRUE(matches("^(a*){2}x$", "x"));
  EXPECT_TRUE(matches("^(a*){2}x$", "ax"));
  EXPECT_TRUE(matches("^X(.?){8,}Y$", "X1234567Y"));
  EXPECT_TRUE(matches("^X(.?){8}Y$", "X1234567Y"));
  EXPECT_FALSE(matches("^X(.?){2}Y$", "X1234567Y"));
}

// The captures belong to the last iteration that consumed something, unless
// the minimum needed an empty one after it.
TEST(LlvmLibcRegexTest, EmptyIterationKeepsTheLastCapture) {
  regex_t re;
  regmatch_t m[2];

  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "(a*)*", REG_EXTENDED), 0);
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "aaa", 2, m, 0), 0);
  EXPECT_EQ(m[1].rm_so, regoff_t(0));
  EXPECT_EQ(m[1].rm_eo, regoff_t(3));
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "x", 2, m, 0), 0);
  EXPECT_EQ(m[1].rm_so, regoff_t(0));
  EXPECT_EQ(m[1].rm_eo, regoff_t(0));
  LIBC_NAMESPACE::regfree(&re);

  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "X(.?){8,}Y", REG_EXTENDED), 0);
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "X1234567Y", 2, m, 0), 0);
  EXPECT_EQ(m[1].rm_so, regoff_t(8));
  EXPECT_EQ(m[1].rm_eo, regoff_t(8));
  LIBC_NAMESPACE::regfree(&re);

  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "X(.?){3,}Y", REG_EXTENDED), 0);
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "X1234567Y", 2, m, 0), 0);
  EXPECT_EQ(m[1].rm_so, regoff_t(7));
  EXPECT_EQ(m[1].rm_eo, regoff_t(8));
  LIBC_NAMESPACE::regfree(&re);
}

TEST(LlvmLibcRegexTest, MatchOffsets) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "b+", REG_EXTENDED), 0);
  regmatch_t m[1];
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "aabbbcc", 1, m, 0), 0);
  // Leftmost, and greedy so the whole run is taken.
  EXPECT_EQ(m[0].rm_so, regoff_t(2));
  EXPECT_EQ(m[0].rm_eo, regoff_t(5));
  LIBC_NAMESPACE::regfree(&re);
}

TEST(LlvmLibcRegexTest, NotbolAndNoteol) {
  EXPECT_FALSE(matches("^abc", "abc", REG_EXTENDED, REG_NOTBOL));
  EXPECT_FALSE(matches("abc$", "abc", REG_EXTENDED, REG_NOTEOL));
  EXPECT_TRUE(matches("abc", "abc", REG_EXTENDED, REG_NOTBOL));
}

TEST(LlvmLibcRegexTest, Backreferences) {
  EXPECT_TRUE(matches("^(ab)\\1$", "abab"));
  EXPECT_FALSE(matches("^(ab)\\1$", "abcd"));
}

TEST(LlvmLibcRegexTest, CompileErrors) {
  EXPECT_EQ(compile_error("a["), REG_EBRACK);
  EXPECT_EQ(compile_error("(a"), REG_EPAREN);
  EXPECT_EQ(compile_error("a)"), REG_EPAREN);
  EXPECT_EQ(compile_error("a\\"), REG_EESCAPE);
  EXPECT_EQ(compile_error("a{2,1}"), REG_BADBR);
  EXPECT_EQ(compile_error("[z-a]"), REG_ERANGE);
  EXPECT_EQ(compile_error("*a"), REG_BADRPT);
}

TEST(LlvmLibcRegexTest, NoSubSuppressesOffsets) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "(a)(b)", REG_EXTENDED | REG_NOSUB),
            0);
  regmatch_t m[3];
  for (int i = 0; i < 3; ++i)
    m[i].rm_so = m[i].rm_eo = -99;
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "ab", 3, m, 0), 0);
  EXPECT_EQ(m[0].rm_so, regoff_t(-99));
  LIBC_NAMESPACE::regfree(&re);
}

TEST(LlvmLibcRegexTest, NoMatchReturnsRegNomatch) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "^zzz$", REG_EXTENDED), 0);
  EXPECT_EQ(LIBC_NAMESPACE::regexec(&re, "abc", 0, nullptr, 0), REG_NOMATCH);
  LIBC_NAMESPACE::regfree(&re);
}

TEST(LlvmLibcRegexTest, PathologicalPatternTerminates) {
  // A nested empty repetition must not loop forever.
  EXPECT_FALSE(matches("^(a*)*$", "aaaaaaaaaaaaaaaaaaaaaaaaaaaab"));
}

TEST(LlvmLibcRegexTest, StartEnd) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "^b(c)$", REG_EXTENDED), 0);
  regmatch_t m[2];
  m[0].rm_so = 1;
  m[0].rm_eo = 3;
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "abcd", 2, m, REG_STARTEND), 0);
  EXPECT_EQ(static_cast<int>(m[0].rm_so), 1);
  EXPECT_EQ(static_cast<int>(m[0].rm_eo), 3);
  EXPECT_EQ(static_cast<int>(m[1].rm_so), 2);
  EXPECT_EQ(static_cast<int>(m[1].rm_eo), 3);
  LIBC_NAMESPACE::regfree(&re);
}

TEST(LlvmLibcRegexTest, TheLongestAlternativeIsTaken) {
  struct {
    const char *pattern;
    const char *text;
    int end;
  } const cases[] = {
      {"a|ab", "ab", 2},      {"(wee|week)(knights|night)", "weeknights", 10},
      {"(a?)(ab)?", "ab", 2}, {"(a|ab)(c|bcd)", "abcd", 4},
      {"x*|b", "b", 1},
  };
  for (const auto &c : cases) {
    regex_t re;
    ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, c.pattern, REG_EXTENDED), 0);
    regmatch_t m[1];
    ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, c.text, 1, m, 0), 0);
    EXPECT_EQ(static_cast<int>(m[0].rm_so), 0);
    EXPECT_EQ(static_cast<int>(m[0].rm_eo), c.end);
    LIBC_NAMESPACE::regfree(&re);
  }
}

TEST(LlvmLibcRegexTest, LongTextMatches) {
  static char text[1001];
  for (size_t i = 0; i < sizeof(text) - 1; ++i)
    text[i] = i % 2 == 0 ? 'a' : 'b';
  EXPECT_TRUE(matches("^[ab]*$", text));
  EXPECT_TRUE(matches("^(ab)*$", text));
  EXPECT_TRUE(matches("^((a|b)(a|b))+$", text));
  EXPECT_FALSE(matches("^(ab)*c", text));
  EXPECT_FALSE(matches(".*c", text));
  EXPECT_TRUE(matches("(a[ab]{255}){3}", text));
}

TEST(LlvmLibcRegexTest, EveryGroupIsReported) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "(a)(b)(c)(d)(e)(f)(g)(h)(i)(j)(k)",
                                    REG_EXTENDED),
            0);
  regmatch_t m[13];
  ASSERT_EQ(LIBC_NAMESPACE::regexec(&re, "abcdefghijk", 13, m, 0), 0);
  EXPECT_EQ(static_cast<int>(m[11].rm_so), 10);
  EXPECT_EQ(static_cast<int>(m[11].rm_eo), 11);
  EXPECT_EQ(static_cast<int>(m[12].rm_so), -1);
  LIBC_NAMESPACE::regfree(&re);
}

// Giving up is not the same as finding nothing.
TEST(LlvmLibcRegexTest, GivingUpIsReported) {
  regex_t re;
  ASSERT_EQ(LIBC_NAMESPACE::regcomp(&re, "\\(\\(a*\\)*\\)*\\2b", 0), 0);
  EXPECT_EQ(LIBC_NAMESPACE::regexec(
                &re, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaac", 0, nullptr, 0),
            REG_ESPACE);
  LIBC_NAMESPACE::regfree(&re);
}

TEST(LlvmLibcRegexTest, AGroupedAnchorMayRepeat) {
  EXPECT_TRUE(matches("(^)*a", "a"));
  EXPECT_TRUE(matches("a($)?", "ab"));
}

// Each further repeat must not multiply the time by the length of the text.
TEST(LlvmLibcRegexTest, ManyRepeatsOnALongLine) {
  static char text[20001];
  for (size_t i = 0; i < sizeof(text) - 1; ++i)
    text[i] = "abc"[i % 3];
  EXPECT_EQ(match_result(".*a.*b.*c.*d", text), REG_NOMATCH);
  EXPECT_EQ(match_result(".*a.*b.*c.*b", text), 0);
}
