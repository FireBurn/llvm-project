//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for glob and globfree.
///
//===----------------------------------------------------------------------===//

#include "hdr/dirent_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/glob_macros.h"
#include "hdr/sys_stat_macros.h"
#include "hdr/types/glob_t.h"
#include "hdr/types/struct_dirent.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/libc_errno.h"
#include "src/fcntl/open.h"
#include "src/glob/glob.h"
#include "src/glob/globfree.h"
#include "src/stdio/remove.h"
#include "src/stdlib/setenv.h"
#include "src/stdlib/unsetenv.h"
#include "src/sys/stat/mkdir.h"
#include "src/unistd/close.h"
#include "src/unistd/rmdir.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

using LlvmLibcGlobTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;
using string_view = LIBC_NAMESPACE::cpp::string_view;

namespace {

constexpr const char *ROOT = "glob.testdir";

void make_file(const char *path) {
  int fd = LIBC_NAMESPACE::open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRWXU);
  ASSERT_GT(fd, 0);
  ASSERT_EQ(LIBC_NAMESPACE::close(fd), 0);
}

// glob.testdir/{a.txt, b.txt, c.log, .hidden, sub/{d.txt, e.log}}
void tear_down_tree();

void build_tree() {
  // A previous run may have left the tree behind, and mkdir would then fail
  // with EEXIST and leave that in errno.
  tear_down_tree();
  ASSERT_EQ(LIBC_NAMESPACE::mkdir(ROOT, S_IRWXU), 0);
  ASSERT_EQ(LIBC_NAMESPACE::mkdir("glob.testdir/sub", S_IRWXU), 0);
  make_file("glob.testdir/a.txt");
  make_file("glob.testdir/b.txt");
  make_file("glob.testdir/c.log");
  make_file("glob.testdir/.hidden");
  make_file("glob.testdir/sub/d.txt");
  make_file("glob.testdir/sub/e.log");
}

void tear_down_tree() {
  LIBC_NAMESPACE::remove("glob.testdir/sub/d.txt");
  LIBC_NAMESPACE::remove("glob.testdir/sub/e.log");
  LIBC_NAMESPACE::rmdir("glob.testdir/sub");
  LIBC_NAMESPACE::remove("glob.testdir/a.txt");
  LIBC_NAMESPACE::remove("glob.testdir/b.txt");
  LIBC_NAMESPACE::remove("glob.testdir/c.log");
  LIBC_NAMESPACE::remove("glob.testdir/.hidden");
  LIBC_NAMESPACE::rmdir(ROOT);
  // Removing what is not there is expected, so the errno it leaves is not
  // the test's business.
  libc_errno = 0;
}

// A directory "fake" holding a, b and sub, which exists only in these hooks.
struct FakeDir {
  size_t next = 0;
};
constexpr const char *FAKE_NAMES[] = {"a", "b", "sub"};
FakeDir fake_dir;
bool fake_dir_open = false;

void *fake_opendir(const char *path) {
  if (string_view(path) != "fake/")
    return nullptr;
  fake_dir.next = 0;
  fake_dir_open = true;
  return &fake_dir;
}

struct dirent *fake_readdir(void *dir) {
  static struct dirent entry;
  FakeDir *d = static_cast<FakeDir *>(dir);
  if (d->next == sizeof(FAKE_NAMES) / sizeof(FAKE_NAMES[0]))
    return nullptr;
  const char *name = FAKE_NAMES[d->next++];
  size_t i = 0;
  for (; name[i] != '\0'; ++i)
    entry.d_name[i] = name[i];
  entry.d_name[i] = '\0';
  // The type is left unknown, so what each name is comes from the stat hook.
  entry.d_type = 0;
  return &entry;
}

void fake_closedir(void *) { fake_dir_open = false; }

int fake_stat(const char *path, struct stat *buf) {
  *buf = {};
  buf->st_mode = (string_view(path) == "fake/sub") ? S_IFDIR : S_IFREG;
  return 0;
}

// The same directory, with the type of each entry given.
struct dirent *fake_readdir_with_types(void *dir) {
  struct dirent *entry = fake_readdir(dir);
  if (entry != nullptr)
    entry->d_type = string_view(entry->d_name) == "sub" ? DT_DIR : DT_REG;
  return entry;
}

bool file_was_examined = false;

int fake_stat_noting_files(const char *path, struct stat *buf) {
  if (string_view(path) == "fake/a" || string_view(path) == "fake/b")
    file_was_examined = true;
  return fake_stat(path, buf);
}

} // anonymous namespace

TEST_F(LlvmLibcGlobTest, FilesPassedByAreNotExamined) {
  glob_t g = {};
  g.gl_opendir = fake_opendir;
  g.gl_readdir = fake_readdir_with_types;
  g.gl_closedir = fake_closedir;
  g.gl_lstat = fake_stat_noting_files;
  g.gl_stat = fake_stat_noting_files;

  file_was_examined = false;
  ASSERT_EQ(LIBC_NAMESPACE::glob("fake/*/c", GLOB_ALTDIRFUNC, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "fake/sub/c");
  EXPECT_FALSE(file_was_examined);
  LIBC_NAMESPACE::globfree(&g);
}

TEST_F(LlvmLibcGlobTest, AlternativeDirectoryFunctionsAreUsedWhenAsked) {
  glob_t g = {};
  g.gl_opendir = fake_opendir;
  g.gl_readdir = fake_readdir;
  g.gl_closedir = fake_closedir;
  g.gl_lstat = fake_stat;
  g.gl_stat = fake_stat;

  // No directory called "fake" exists, so anything found came from the hooks.
  ASSERT_EQ(LIBC_NAMESPACE::glob("fake/*", GLOB_ALTDIRFUNC, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(3));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "fake/a");
  EXPECT_TRUE(string_view(g.gl_pathv[1]) == "fake/b");
  EXPECT_TRUE(string_view(g.gl_pathv[2]) == "fake/sub");
  // The directory the hooks opened was closed through them.
  EXPECT_FALSE(fake_dir_open);
  LIBC_NAMESPACE::globfree(&g);
}

TEST_F(LlvmLibcGlobTest, WithoutTheFlagTheHooksAreIgnored) {
  glob_t g = {};
  g.gl_opendir = fake_opendir;
  g.gl_readdir = fake_readdir;
  g.gl_closedir = fake_closedir;
  g.gl_lstat = fake_stat;
  g.gl_stat = fake_stat;

  ASSERT_EQ(LIBC_NAMESPACE::glob("fake/*", 0, nullptr, &g), GLOB_NOMATCH);
  EXPECT_FALSE(fake_dir_open);
  LIBC_NAMESPACE::globfree(&g);
}

TEST_F(LlvmLibcGlobTest, MatchesAndSorts) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*.txt", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(2));
  // The results come back in order without the caller asking.
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/a.txt");
  EXPECT_TRUE(string_view(g.gl_pathv[1]) == "glob.testdir/b.txt");
  EXPECT_TRUE(g.gl_pathv[2] == nullptr);
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, LeadingPeriodIsNotMatchedByAStar) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*", 0, nullptr, &g), 0);
  // A star does not match the leading period of .hidden, so the four visible
  // names are all that come back.
  ASSERT_EQ(g.gl_pathc, size_t(4));
  for (size_t i = 0; i < g.gl_pathc; ++i)
    EXPECT_FALSE(string_view(g.gl_pathv[i]) == "glob.testdir/.hidden");
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, MatchesAcrossADirectoryComponent) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*/*.log", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/sub/e.log");
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, QuestionMarkAndBrackets) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/?.txt", 0, nullptr, &g), 0);
  EXPECT_EQ(g.gl_pathc, size_t(2));
  LIBC_NAMESPACE::globfree(&g);

  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/[ab].txt", 0, nullptr, &g), 0);
  EXPECT_EQ(g.gl_pathc, size_t(2));
  LIBC_NAMESPACE::globfree(&g);

  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/[a].txt", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/a.txt");
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, LiteralPatternNeedsThePathToExist) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/a.txt", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  LIBC_NAMESPACE::globfree(&g);

  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/none.txt", 0, nullptr, &g),
            GLOB_NOMATCH);
  LIBC_NAMESPACE::globfree(&g);
  // A glob which found nothing leaves behind the errno of the lookup that
  // failed.
  libc_errno = 0;

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, NoMatch) {
  build_tree();

  glob_t g;
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*.zzz", 0, nullptr, &g),
            GLOB_NOMATCH);
  LIBC_NAMESPACE::globfree(&g);
  libc_errno = 0;

  // GLOB_NOCHECK makes an unmatched pattern stand for itself.
  ASSERT_EQ(
      LIBC_NAMESPACE::glob("glob.testdir/*.zzz", GLOB_NOCHECK, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/*.zzz");
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, Mark) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/s*", GLOB_MARK, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  // GLOB_MARK puts a slash on the names which are directories.
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/sub/");
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, TrailingSlashInThePattern) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/sub/", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/sub/");
  LIBC_NAMESPACE::globfree(&g);

  // The slash GLOB_MARK asks for is already there, so it is not doubled.
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/sub/", GLOB_MARK, nullptr, &g),
            0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir/sub/");
  LIBC_NAMESPACE::globfree(&g);

  // A trailing slash also means only directories match.
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/a.txt/", 0, nullptr, &g),
            GLOB_NOMATCH);
  LIBC_NAMESPACE::globfree(&g);
  libc_errno = 0;

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, RepeatedSlashesAreKeptAsWritten) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir//sub", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_TRUE(string_view(g.gl_pathv[0]) == "glob.testdir//sub");
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, Append) {
  build_tree();

  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*.txt", 0, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(2));
  // A second call with GLOB_APPEND adds to the list rather than replacing it.
  ASSERT_EQ(
      LIBC_NAMESPACE::glob("glob.testdir/*.log", GLOB_APPEND, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(3));
  EXPECT_TRUE(string_view(g.gl_pathv[2]) == "glob.testdir/c.log");
  EXPECT_TRUE(g.gl_pathv[3] == nullptr);
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, DoOffs) {
  build_tree();

  glob_t g;
  g.gl_offs = 2;
  ASSERT_EQ(
      LIBC_NAMESPACE::glob("glob.testdir/*.txt", GLOB_DOOFFS, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(2));
  // The reserved slots are left null for the caller to fill in.
  EXPECT_TRUE(g.gl_pathv[0] == nullptr);
  EXPECT_TRUE(g.gl_pathv[1] == nullptr);
  EXPECT_TRUE(string_view(g.gl_pathv[2]) == "glob.testdir/a.txt");
  EXPECT_TRUE(g.gl_pathv[4] == nullptr);
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, NoSort) {
  build_tree();

  glob_t g;
  ASSERT_EQ(
      LIBC_NAMESPACE::glob("glob.testdir/*.txt", GLOB_NOSORT, nullptr, &g), 0);
  // The order is unspecified, but everything still has to be there.
  EXPECT_EQ(g.gl_pathc, size_t(2));
  LIBC_NAMESPACE::globfree(&g);

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, UnreadableDirectoryIsNotAnErrorByDefault) {
  glob_t g;
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.no.such.dir/*", 0, nullptr, &g),
            GLOB_NOMATCH);
  LIBC_NAMESPACE::globfree(&g);

  // With GLOB_ERR the same walk stops instead, because a directory which had
  // to be read could not be.
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.no.such.dir/*", GLOB_ERR, nullptr, &g),
            GLOB_ABORTED);
  LIBC_NAMESPACE::globfree(&g);
  libc_errno = 0;
}

TEST_F(LlvmLibcGlobTest, GlobErrOnlyAppliesToDirectoriesThatAreRead) {
  build_tree();

  // The last component is literal, so no directory is read and a missing
  // path is simply not a match even under GLOB_ERR.
  glob_t g;
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/nodir/x", GLOB_ERR, nullptr, &g),
            GLOB_NOMATCH);
  LIBC_NAMESPACE::globfree(&g);
  libc_errno = 0;

  // A wildcard which turns up files rather than directories skips them
  // rather than treating them as unreadable.
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*/x", GLOB_ERR, nullptr, &g),
            GLOB_NOMATCH);
  LIBC_NAMESPACE::globfree(&g);
  libc_errno = 0;

  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, GlobfreeToleratesAnEmptyResult) {
  glob_t g;
  g.gl_pathc = 0;
  g.gl_pathv = nullptr;
  g.gl_offs = 0;
  LIBC_NAMESPACE::globfree(&g);
  LIBC_NAMESPACE::globfree(nullptr);
}

TEST_F(LlvmLibcGlobTest, BracesGiveEachAlternativeInOrder) {
  build_tree();
  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/{sub/{e,d}.*,b.txt,none,a*}",
                                 GLOB_BRACE, nullptr, &g),
            0);
  ASSERT_EQ(g.gl_pathc, size_t(4));
  EXPECT_STREQ(g.gl_pathv[0], "glob.testdir/sub/e.log");
  EXPECT_STREQ(g.gl_pathv[1], "glob.testdir/sub/d.txt");
  EXPECT_STREQ(g.gl_pathv[2], "glob.testdir/b.txt");
  EXPECT_STREQ(g.gl_pathv[3], "glob.testdir/a.txt");
  LIBC_NAMESPACE::globfree(&g);

  // Without the flag, and where there is no expression to expand, a brace is
  // an ordinary character.
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/{a,b}.txt", 0, nullptr, &g),
            GLOB_NOMATCH);
  EXPECT_EQ(
      LIBC_NAMESPACE::glob("glob.testdir/{a.txt", GLOB_BRACE, nullptr, &g),
      GLOB_NOMATCH);
  EXPECT_EQ(LIBC_NAMESPACE::glob("glob.testdir/\\{a,b\\}.txt", GLOB_BRACE,
                                 nullptr, &g),
            GLOB_NOMATCH);

  // The pattern is given back whole when none of its alternatives matched.
  ASSERT_EQ(
      LIBC_NAMESPACE::glob("{no,ne}", GLOB_BRACE | GLOB_NOCHECK, nullptr, &g),
      0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_STREQ(g.gl_pathv[0], "{no,ne}");
  LIBC_NAMESPACE::globfree(&g);
  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, ATildeIsTheHomeDirectory) {
  build_tree();
  ASSERT_EQ(LIBC_NAMESPACE::setenv("HOME", "glob.testdir", 1), 0);
  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("~/*.txt", GLOB_TILDE, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(2));
  EXPECT_STREQ(g.gl_pathv[0], "glob.testdir/a.txt");
  LIBC_NAMESPACE::globfree(&g);

  ASSERT_EQ(LIBC_NAMESPACE::glob("~", GLOB_TILDE | GLOB_MARK, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_STREQ(g.gl_pathv[0], "glob.testdir/");
  LIBC_NAMESPACE::globfree(&g);

  EXPECT_EQ(LIBC_NAMESPACE::glob("~/a.txt", 0, nullptr, &g), GLOB_NOMATCH);
  tear_down_tree();
}

TEST_F(LlvmLibcGlobTest, ATildeWithNoHomeIsLiteralUnlessChecked) {
  ASSERT_EQ(LIBC_NAMESPACE::unsetenv("HOME"), 0);
  glob_t g;
  ASSERT_EQ(
      LIBC_NAMESPACE::glob("~/none", GLOB_TILDE | GLOB_NOCHECK, nullptr, &g),
      0);
  EXPECT_STREQ(g.gl_pathv[0], "~/none");
  LIBC_NAMESPACE::globfree(&g);
  EXPECT_EQ(LIBC_NAMESPACE::glob("~/none", GLOB_TILDE_CHECK | GLOB_NOCHECK,
                                 nullptr, &g),
            GLOB_NOMATCH);
}

TEST_F(LlvmLibcGlobTest, NoMagicReturnsAPatternWithoutMetacharacters) {
  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("no.such", GLOB_NOMAGIC, nullptr, &g), 0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_STREQ(g.gl_pathv[0], "no.such");
  EXPECT_EQ(g.gl_flags & GLOB_MAGCHAR, 0);
  LIBC_NAMESPACE::globfree(&g);
  EXPECT_EQ(LIBC_NAMESPACE::glob("no.such*", GLOB_NOMAGIC, nullptr, &g),
            GLOB_NOMATCH);
}

TEST_F(LlvmLibcGlobTest, OnlyDirAndPeriodChooseWhatIsListed) {
  build_tree();
  glob_t g;
  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*", GLOB_ONLYDIR, nullptr, &g),
            0);
  // A filesystem that does not say what an entry is may list more.
  EXPECT_GE(g.gl_pathc, size_t(1));
  EXPECT_STREQ(g.gl_pathv[g.gl_pathc - 1], "glob.testdir/sub");
  EXPECT_NE(g.gl_flags & GLOB_MAGCHAR, 0);
  LIBC_NAMESPACE::globfree(&g);

  ASSERT_EQ(LIBC_NAMESPACE::glob("glob.testdir/*den", GLOB_PERIOD, nullptr, &g),
            0);
  ASSERT_EQ(g.gl_pathc, size_t(1));
  EXPECT_STREQ(g.gl_pathv[0], "glob.testdir/.hidden");
  LIBC_NAMESPACE::globfree(&g);
  tear_down_tree();
}
