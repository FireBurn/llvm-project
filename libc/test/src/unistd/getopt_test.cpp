//===-- Unittests for getopt ----------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/unistd/getopt.h"
#include "test/UnitTest/Test.h"

#include "src/__support/CPP/array.h"
#include "src/stdio/fflush.h"
#include "src/stdio/fopencookie.h"

using LIBC_NAMESPACE::cpp::array;

namespace test_globals {
char *optarg;
int optind = 1;
int optopt;
int opterr = 1;

unsigned optpos;
} // namespace test_globals

// This can't be a constructor because it will get run before the constructor
// which sets the default state in getopt.
void set_state(FILE *errstream) {
  LIBC_NAMESPACE::impl::set_getopt_state(
      &test_globals::optarg, &test_globals::optind, &test_globals::optopt,
      &test_globals::optpos, &test_globals::opterr, errstream);
}

static void my_memcpy(char *dest, const char *src, size_t size) {
  for (size_t i = 0; i < size; i++)
    dest[i] = src[i];
}

ssize_t cookie_write(void *cookie, const char *buf, size_t size) {
  char **pos = static_cast<char **>(cookie);
  my_memcpy(*pos, buf, size);
  *pos += size;
  return size;
}

static cookie_io_functions_t cookie{nullptr, &cookie_write, nullptr, nullptr};

// TODO: <stdio> could be either llvm-libc's or the system libc's. The former
// doesn't currently support fmemopen but does have fopencookie. In the future
// just use that instead. This memopen does no error checking for the size
// of the buffer, etc.
FILE *memopen(char **pos) {
  return LIBC_NAMESPACE::fopencookie(pos, "w", cookie);
}

struct LlvmLibcGetoptTest : public LIBC_NAMESPACE::testing::Test {
  FILE *errstream;
  char buf[256];
  char *pos = buf;

  void reset_errstream() { pos = buf; }
  const char *get_error_msg() {
    LIBC_NAMESPACE::fflush(errstream);
    return buf;
  }

  void SetUp() override {
    ASSERT_TRUE(!!(errstream = memopen(&pos)));
    set_state(errstream);
    ASSERT_EQ(test_globals::optind, 1);
  }

  void TearDown() override {
    test_globals::optind = 1;
    test_globals::opterr = 1;
  }
};

// This is safe because getopt doesn't currently permute argv like GNU's getopt
// does so this just helps silence warnings.
char *operator""_c(const char *c, size_t) { return const_cast<char *>(c); }

TEST_F(LlvmLibcGetoptTest, NoMatch) {
  array<char *, 3> argv{"prog"_c, "arg1"_c, nullptr};

  // optind >= argc
  EXPECT_EQ(LIBC_NAMESPACE::getopt(1, argv.data(), "..."), -1);

  // argv[optind] == nullptr
  test_globals::optind = 2;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(100, argv.data(), "..."), -1);

  // argv[optind][0] != '-'
  test_globals::optind = 1;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "a"), -1);
  ASSERT_EQ(test_globals::optind, 1);

  // argv[optind] == "-"
  argv[1] = "-"_c;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "a"), -1);
  ASSERT_EQ(test_globals::optind, 1);

  // argv[optind] == "--", then return -1 and incremement optind
  argv[1] = "--"_c;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "a"), -1);
  EXPECT_EQ(test_globals::optind, 2);
}

TEST_F(LlvmLibcGetoptTest, ZeroMeansStartAgain) {
  array<char *, 4> argv{"prog"_c, "-a"_c, "operand"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(3, argv.data(), "a"), int('a'));
  EXPECT_EQ(test_globals::optind, 2);

  // Zero is not an index into anything: the first argument is the program's
  // own name and was never an option. It asks for the scan to start again,
  // which is how a program that parses its arguments twice does the second
  // pass.
  test_globals::optind = 0;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(3, argv.data(), "a"), int('a'));
  EXPECT_EQ(test_globals::optind, 2);
  // And what is left is the operand, not the program's own name.
  EXPECT_STREQ(argv[test_globals::optind], "operand");
}

TEST_F(LlvmLibcGetoptTest, WrongMatch) {
  array<char *, 3> argv{"prog"_c, "-b"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "a"), int('?'));
  EXPECT_EQ(test_globals::optopt, (int)'b');
  // The argument is eaten even though it named no option, so that the scan
  // moves on rather than being handed the same one again.
  EXPECT_EQ(test_globals::optind, 2);
  EXPECT_STREQ(get_error_msg(), "prog: illegal option -- b\n");

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "a"), -1);
}

TEST_F(LlvmLibcGetoptTest, WrongMatchInACluster) {
  array<char *, 3> argv{"prog"_c, "-abc"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "ac"), int('a'));
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "ac"), int('?'));
  EXPECT_EQ(test_globals::optopt, (int)'b');
  // Only the one character is eaten; what follows it in the same argument
  // is still to be read.
  EXPECT_EQ(test_globals::optind, 1);
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "ac"), int('c'));
  EXPECT_EQ(test_globals::optind, 2);
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "ac"), -1);
}

TEST_F(LlvmLibcGetoptTest, OpterrFalse) {
  array<char *, 3> argv{"prog"_c, "-b"_c, nullptr};

  test_globals::opterr = 0;
  set_state(errstream);
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "a"), int('?'));
  EXPECT_EQ(test_globals::optopt, (int)'b');
  EXPECT_EQ(test_globals::optind, 2);
  EXPECT_STREQ(get_error_msg(), "");
}

TEST_F(LlvmLibcGetoptTest, MissingArg) {
  array<char *, 3> argv{"prog"_c, "-b"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), ":b:"), (int)':');
  ASSERT_EQ(test_globals::optind, 2);
  EXPECT_STREQ(get_error_msg(), "prog: option requires an argument -- b\n");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), ":b:"), -1);
  reset_errstream();
  test_globals::optind = 1;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "b:"), int('?'));
  EXPECT_EQ(test_globals::optind, 2);
  EXPECT_STREQ(get_error_msg(), "prog: option requires an argument -- b\n");
}

TEST_F(LlvmLibcGetoptTest, ParseArgInCurrent) {
  array<char *, 3> argv{"prog"_c, "-barg"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "b:"), (int)'b');
  EXPECT_STREQ(test_globals::optarg, "arg");
  EXPECT_EQ(test_globals::optind, 2);
}

TEST_F(LlvmLibcGetoptTest, ParseArgInNext) {
  array<char *, 4> argv{"prog"_c, "-b"_c, "arg"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(3, argv.data(), "b:"), (int)'b');
  EXPECT_STREQ(test_globals::optarg, "arg");
  EXPECT_EQ(test_globals::optind, 3);
}

TEST_F(LlvmLibcGetoptTest, ParseMultiInOne) {
  array<char *, 3> argv{"prog"_c, "-abc"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "abc"), (int)'a');
  ASSERT_EQ(test_globals::optind, 1);
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "abc"), (int)'b');
  ASSERT_EQ(test_globals::optind, 1);
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "abc"), (int)'c');
  EXPECT_EQ(test_globals::optind, 2);
}

// An option after an operand is still an option, and the operands are left
// at the end in the order they were given. This is what lets a command be
// written "mount tmpfs /tmp -t tmpfs", which a great deal of software does.
TEST_F(LlvmLibcGetoptTest, OptionAfterAnOperand) {
  array<char *, 5> argv{"prog"_c, "src"_c, "dst"_c, "-b"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(4, argv.data(), "b"), (int)'b');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(4, argv.data(), "b"), -1);
  EXPECT_EQ(test_globals::optind, 2);
  EXPECT_STREQ(argv[2], "src");
  EXPECT_STREQ(argv[3], "dst");
}

// The argument of an option moved over an operand comes with it.
TEST_F(LlvmLibcGetoptTest, OptionWithArgumentAfterAnOperand) {
  array<char *, 6> argv{"prog"_c, "src"_c, "-b"_c, "arg"_c, "dst"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "b:"), (int)'b');
  EXPECT_STREQ(test_globals::optarg, "arg");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "b:"), -1);
  EXPECT_EQ(test_globals::optind, 3);
  EXPECT_STREQ(argv[3], "src");
  EXPECT_STREQ(argv[4], "dst");
}

// A leading '+' asks for the POSIX order, where the first operand ends the
// options and everything after it is an operand whatever it looks like.
TEST_F(LlvmLibcGetoptTest, PlusStopsAtTheFirstOperand) {
  array<char *, 5> argv{"prog"_c, "src"_c, "-b"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(3, argv.data(), "+b"), -1);
  EXPECT_EQ(test_globals::optind, 1);
  EXPECT_STREQ(argv[1], "src");
}

// A lone dash is an operand, not an option, and is carried along as one.
TEST_F(LlvmLibcGetoptTest, ALoneDashIsAnOperand) {
  array<char *, 4> argv{"prog"_c, "-"_c, "-b"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(3, argv.data(), "b"), (int)'b');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(3, argv.data(), "b"), -1);
  EXPECT_EQ(test_globals::optind, 2);
  EXPECT_STREQ(argv[2], "-");
}

// A leading '-' returns each operand as the value 1, with its text in optarg
// and in the order given, which is how iptables reads its rules.
TEST_F(LlvmLibcGetoptTest, DashFirstReturnsOperandsInOrder) {
  array<char *, 6> argv{"prog"_c, "-b"_c, "one"_c, "-b"_c, "two"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "-b"), (int)'b');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "-b"), 1);
  EXPECT_STREQ(test_globals::optarg, "one");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "-b"), (int)'b');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "-b"), 1);
  EXPECT_STREQ(test_globals::optarg, "two");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(5, argv.data(), "-b"), -1);
  EXPECT_EQ(test_globals::optind, 5);
}

// A ':' after the leading '-' still asks for ':' on a missing argument.
TEST_F(LlvmLibcGetoptTest, DashThenColonReportsAMissingArgumentWithColon) {
  array<char *, 3> argv{"prog"_c, "-c"_c, nullptr};

  test_globals::opterr = 0;
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "-:c:"), (int)':');
}

// "w::" is the GNU form of an optional argument: it is taken from the rest of
// the same argument and never from the next one, which stays an option.
TEST_F(LlvmLibcGetoptTest, OptionalArgumentIsOnlyTheAttachedOne) {
  array<char *, 5> argv{"prog"_c, "-w"_c, "-v"_c, "-w5"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(4, argv.data(), "vw::"), (int)'w');
  EXPECT_EQ(test_globals::optarg, nullptr);
  EXPECT_EQ(LIBC_NAMESPACE::getopt(4, argv.data(), "vw::"), (int)'v');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(4, argv.data(), "vw::"), (int)'w');
  EXPECT_STREQ(test_globals::optarg, "5");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(4, argv.data(), "vw::"), -1);
  EXPECT_EQ(test_globals::optind, 4);
}

// A cluster ends at an optional argument as it does at a required one.
TEST_F(LlvmLibcGetoptTest, OptionalArgumentTakesTheRestOfACluster) {
  array<char *, 3> argv{"prog"_c, "-vw12"_c, nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "vw::"), (int)'v');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "vw::"), (int)'w');
  EXPECT_STREQ(test_globals::optarg, "12");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(2, argv.data(), "vw::"), -1);
}

// The operands before a cluster stay where they are until all of it was read.
TEST_F(LlvmLibcGetoptTest, OperandBeforeAClusterIsKept) {
  array<char *, 7> argv{"prog"_c, "src"_c, "-abc"_c, "value"_c,
                        "dst"_c,  "-a"_c,  nullptr};

  EXPECT_EQ(LIBC_NAMESPACE::getopt(6, argv.data(), "abc:"), (int)'a');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(6, argv.data(), "abc:"), (int)'b');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(6, argv.data(), "abc:"), (int)'c');
  EXPECT_STREQ(test_globals::optarg, "value");
  EXPECT_EQ(LIBC_NAMESPACE::getopt(6, argv.data(), "abc:"), (int)'a');
  EXPECT_EQ(LIBC_NAMESPACE::getopt(6, argv.data(), "abc:"), -1);
  EXPECT_EQ(test_globals::optind, 4);
  EXPECT_STREQ(argv[1], "-abc");
  EXPECT_STREQ(argv[2], "value");
  EXPECT_STREQ(argv[3], "-a");
  EXPECT_STREQ(argv[4], "src");
  EXPECT_STREQ(argv[5], "dst");
}
