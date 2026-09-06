//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the shadow group database
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/struct_sgrp.h"
#include "src/gshadow/endsgent.h"
#include "src/gshadow/fgetsgent.h"
#include "src/gshadow/fgetsgent_r.h"
#include "src/gshadow/getsgent.h"
#include "src/gshadow/getsgent_r.h"
#include "src/gshadow/getsgnam.h"
#include "src/gshadow/getsgnam_r.h"
#include "src/gshadow/gshadow_utils.h"
#include "src/gshadow/putsgent.h"
#include "src/gshadow/setsgent.h"
#include "src/stdio/fclose.h"
#include "src/stdio/fopen.h"
#include "src/stdio/fputs.h"
#include "src/stdio/fwrite.h"
#include "src/stdio/remove.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

static constexpr char FILE_CONTENTS[] = "wheel:$y$hash:root:alice,bob\n"
                                        "empty:!::\n";

namespace {

class LlvmLibcGshadowTest : public LIBC_NAMESPACE::testing::ErrnoCheckingTest {
public:
  void SetUp() override {
    LIBC_NAMESPACE::testing::ErrnoCheckingTest::SetUp();
    path = libc_make_test_file_path("gshadow_test.gshadow");
    ::FILE *f = LIBC_NAMESPACE::fopen(path, "w");
    ASSERT_FALSE(f == nullptr);
    ASSERT_EQ(
        LIBC_NAMESPACE::fwrite(FILE_CONTENTS, 1, sizeof(FILE_CONTENTS) - 1, f),
        sizeof(FILE_CONTENTS) - 1);
    ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);
    LIBC_NAMESPACE::gshadow_db::TESTONLY_set_gshadow_path(path);
  }

  void TearDown() override {
    LIBC_NAMESPACE::endsgent();
    LIBC_NAMESPACE::remove(path);
    LIBC_NAMESPACE::testing::ErrnoCheckingTest::TearDown();
  }

  LIBC_NAMESPACE::CString path;
};

} // anonymous namespace

TEST_F(LlvmLibcGshadowTest, LookUpByName) {
  struct sgrp *entry = LIBC_NAMESPACE::getsgnam("wheel");
  ASSERT_FALSE(entry == nullptr);
  ASSERT_STREQ(entry->sg_namp, "wheel");
  ASSERT_STREQ(entry->sg_passwd, "$y$hash");
  ASSERT_FALSE(entry->sg_adm == nullptr);
  ASSERT_STREQ(entry->sg_adm[0], "root");
  ASSERT_TRUE(entry->sg_adm[1] == nullptr);
  ASSERT_FALSE(entry->sg_mem == nullptr);
  ASSERT_STREQ(entry->sg_mem[0], "alice");
  ASSERT_STREQ(entry->sg_mem[1], "bob");
  ASSERT_TRUE(entry->sg_mem[2] == nullptr);
}

TEST_F(LlvmLibcGshadowTest, GroupWithNobodyInIt) {
  struct sgrp *entry = LIBC_NAMESPACE::getsgnam("empty");
  ASSERT_FALSE(entry == nullptr);
  ASSERT_STREQ(entry->sg_namp, "empty");
  ASSERT_FALSE(entry->sg_adm == nullptr);
  ASSERT_TRUE(entry->sg_adm[0] == nullptr);
  ASSERT_FALSE(entry->sg_mem == nullptr);
  ASSERT_TRUE(entry->sg_mem[0] == nullptr);
}

TEST_F(LlvmLibcGshadowTest, NameThatIsNotThere) {
  ASSERT_TRUE(LIBC_NAMESPACE::getsgnam("nogroup") == nullptr);
}

TEST_F(LlvmLibcGshadowTest, WalkTheWholeFile) {
  LIBC_NAMESPACE::setsgent();

  struct sgrp *first = LIBC_NAMESPACE::getsgent();
  ASSERT_FALSE(first == nullptr);
  ASSERT_STREQ(first->sg_namp, "wheel");

  struct sgrp *second = LIBC_NAMESPACE::getsgent();
  ASSERT_FALSE(second == nullptr);
  ASSERT_STREQ(second->sg_namp, "empty");

  ASSERT_TRUE(LIBC_NAMESPACE::getsgent() == nullptr);

  LIBC_NAMESPACE::setsgent();
  struct sgrp *again = LIBC_NAMESPACE::getsgent();
  ASSERT_FALSE(again == nullptr);
  ASSERT_STREQ(again->sg_namp, "wheel");
}

TEST_F(LlvmLibcGshadowTest, ReadFromAStream) {
  ::FILE *f = LIBC_NAMESPACE::fopen(path, "r");
  ASSERT_FALSE(f == nullptr);

  struct sgrp *first = LIBC_NAMESPACE::fgetsgent(f);
  ASSERT_FALSE(first == nullptr);
  ASSERT_STREQ(first->sg_namp, "wheel");

  struct sgrp *second = LIBC_NAMESPACE::fgetsgent(f);
  ASSERT_FALSE(second == nullptr);
  ASSERT_STREQ(second->sg_namp, "empty");

  ASSERT_TRUE(LIBC_NAMESPACE::fgetsgent(f) == nullptr);
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);
}

TEST_F(LlvmLibcGshadowTest, CallerSuppliedBuffers) {
  struct sgrp entry;
  char buf[256];
  struct sgrp *result = nullptr;

  ASSERT_EQ(
      LIBC_NAMESPACE::getsgnam_r("wheel", &entry, buf, sizeof(buf), &result),
      0);
  ASSERT_TRUE(result == &entry);
  ASSERT_STREQ(entry.sg_namp, "wheel");
  ASSERT_STREQ(entry.sg_mem[0], "alice");

  ASSERT_EQ(
      LIBC_NAMESPACE::getsgnam_r("nogroup", &entry, buf, sizeof(buf), &result),
      0);
  ASSERT_TRUE(result == nullptr);

  LIBC_NAMESPACE::setsgent();
  ASSERT_EQ(LIBC_NAMESPACE::getsgent_r(&entry, buf, sizeof(buf), &result), 0);
  ASSERT_TRUE(result == &entry);
  ASSERT_STREQ(entry.sg_namp, "wheel");

  ::FILE *f = LIBC_NAMESPACE::fopen(path, "r");
  ASSERT_FALSE(f == nullptr);
  ASSERT_EQ(LIBC_NAMESPACE::fgetsgent_r(f, &entry, buf, sizeof(buf), &result),
            0);
  ASSERT_TRUE(result == &entry);
  ASSERT_STREQ(entry.sg_namp, "wheel");
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);
}

TEST_F(LlvmLibcGshadowTest, BufferTooSmall) {
  struct sgrp entry;
  char buf[4];
  struct sgrp *result = nullptr;
  ASSERT_EQ(
      LIBC_NAMESPACE::getsgnam_r("wheel", &entry, buf, sizeof(buf), &result),
      ERANGE);
  ASSERT_TRUE(result == nullptr);
}

// A later read must leave the first result as it was.
TEST_F(LlvmLibcGshadowTest, WalkIntoTheCallersBuffer) {
  struct sgrp first, second;
  char first_buf[256], second_buf[256];
  struct sgrp *result = nullptr;

  LIBC_NAMESPACE::setsgent();
  ASSERT_EQ(LIBC_NAMESPACE::getsgent_r(&first, first_buf, 8, &result), ERANGE);
  ASSERT_TRUE(result == nullptr);
  ASSERT_EQ(
      LIBC_NAMESPACE::getsgent_r(&first, first_buf, sizeof(first_buf), &result),
      0);
  ASSERT_EQ(LIBC_NAMESPACE::getsgent_r(&second, second_buf, sizeof(second_buf),
                                       &result),
            0);
  ASSERT_STREQ(second.sg_namp, "empty");
  ASSERT_STREQ(first.sg_namp, "wheel");
  ASSERT_STREQ(first.sg_passwd, "$y$hash");
  ASSERT_STREQ(first.sg_adm[0], "root");
  ASSERT_STREQ(first.sg_mem[0], "alice");
  ASSERT_STREQ(first.sg_mem[1], "bob");
  ASSERT_TRUE(first.sg_mem[2] == nullptr);
  ASSERT_EQ(
      LIBC_NAMESPACE::getsgent_r(&first, first_buf, sizeof(first_buf), &result),
      ENOENT);
  ASSERT_TRUE(result == nullptr);
}

TEST_F(LlvmLibcGshadowTest, WriteAnEntryOut) {
  auto out = libc_make_test_file_path("gshadow_test.out");
  ::FILE *f = LIBC_NAMESPACE::fopen(out, "w");
  ASSERT_FALSE(f == nullptr);

  struct sgrp *entry = LIBC_NAMESPACE::getsgnam("wheel");
  ASSERT_FALSE(entry == nullptr);
  ASSERT_EQ(LIBC_NAMESPACE::putsgent(entry, f), 0);
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);

  ::FILE *r = LIBC_NAMESPACE::fopen(out, "r");
  ASSERT_FALSE(r == nullptr);
  struct sgrp *read = LIBC_NAMESPACE::fgetsgent(r);
  ASSERT_FALSE(read == nullptr);
  ASSERT_STREQ(read->sg_namp, "wheel");
  ASSERT_STREQ(read->sg_mem[0], "alice");
  ASSERT_STREQ(read->sg_mem[1], "bob");
  ASSERT_EQ(LIBC_NAMESPACE::fclose(r), 0);
  ASSERT_EQ(LIBC_NAMESPACE::remove(out), 0);
}

TEST_F(LlvmLibcGshadowTest, CommentsArePassedOver) {
  constexpr char CONTENTS[] = "# a comment\nwheel:!:root:alice\n";
  ::FILE *f = LIBC_NAMESPACE::fopen(path, "w");
  ASSERT_FALSE(f == nullptr);
  ASSERT_EQ(LIBC_NAMESPACE::fwrite(CONTENTS, 1, sizeof(CONTENTS) - 1, f),
            sizeof(CONTENTS) - 1);
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);

  struct sgrp *entry = LIBC_NAMESPACE::getsgent();
  ASSERT_FALSE(entry == nullptr);
  EXPECT_STREQ(entry->sg_namp, "wheel");
}

TEST_F(LlvmLibcGshadowTest, TooManyMembersForTheBufferIsNotAMiss) {
  constexpr char CONTENTS[] = "wheel:!::a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p\n";
  ::FILE *f = LIBC_NAMESPACE::fopen(path, "w");
  ASSERT_FALSE(f == nullptr);
  ASSERT_EQ(LIBC_NAMESPACE::fwrite(CONTENTS, 1, sizeof(CONTENTS) - 1, f),
            sizeof(CONTENTS) - 1);
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);

  struct sgrp entry;
  struct sgrp *result = nullptr;
  // The line fits, and the list of pointers does not.
  alignas(char *) char small[128];
  EXPECT_EQ(LIBC_NAMESPACE::getsgnam_r("wheel", &entry, small, sizeof(small),
                                       &result),
            ERANGE);
  alignas(char *) char large[2048];
  ASSERT_EQ(LIBC_NAMESPACE::getsgnam_r("wheel", &entry, large, sizeof(large),
                                       &result),
            0);
  ASSERT_TRUE(result == &entry);
  EXPECT_STREQ(entry.sg_mem[15], "p");
}

// More members than fit on a line of any fixed size.
TEST_F(LlvmLibcGshadowTest, AnyNumberOfMembers) {
  constexpr size_t MEMBERS = 3000;
  ::FILE *f = LIBC_NAMESPACE::fopen(path, "w");
  ASSERT_FALSE(f == nullptr);
  ASSERT_GE(LIBC_NAMESPACE::fputs("wheel:!:root:a", f), 0);
  for (size_t i = 1; i < MEMBERS; ++i)
    ASSERT_GE(LIBC_NAMESPACE::fputs(",a", f), 0);
  ASSERT_GE(LIBC_NAMESPACE::fputs("\nlast:!::\n", f), 0);
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);

  LIBC_NAMESPACE::setsgent();
  struct sgrp *entry = LIBC_NAMESPACE::getsgent();
  ASSERT_FALSE(entry == nullptr);
  ASSERT_STREQ(entry->sg_mem[MEMBERS - 1], "a");
  ASSERT_TRUE(entry->sg_mem[MEMBERS] == nullptr);

  f = LIBC_NAMESPACE::fopen(path, "r");
  ASSERT_FALSE(f == nullptr);
  entry = LIBC_NAMESPACE::fgetsgent(f);
  ASSERT_FALSE(entry == nullptr);
  ASSERT_STREQ(entry->sg_mem[MEMBERS - 1], "a");
  ASSERT_EQ(LIBC_NAMESPACE::fclose(f), 0);

  // The line fits in this but its members do not, and the entry is still the
  // next one afterwards.
  LIBC_NAMESPACE::setsgent();
  struct sgrp mine;
  struct sgrp *result = nullptr;
  alignas(char *) static char buf[64 * 1024];
  ASSERT_EQ(LIBC_NAMESPACE::getsgent_r(&mine, buf, 2 * MEMBERS + 100, &result),
            ERANGE);
  ASSERT_EQ(LIBC_NAMESPACE::getsgent_r(&mine, buf, sizeof(buf), &result), 0);
  ASSERT_STREQ(mine.sg_namp, "wheel");
  ASSERT_STREQ(mine.sg_mem[MEMBERS - 1], "a");
}
