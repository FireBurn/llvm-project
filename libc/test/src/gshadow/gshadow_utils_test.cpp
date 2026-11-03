//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the gshadow line parser
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/CPP/span.h"
#include "src/gshadow/gshadow_utils.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::cpp::span;

static bool parse(char *line, struct sgrp *entry) {
  size_t len = 0;
  while (line[len] != '\0')
    ++len;
  alignas(char *) static char lists[256];
  return LIBC_NAMESPACE::pwd::parse_line(span<char>(line, len + 1),
                                         span<char>(lists), entry)
      .has_value();
}

TEST(LlvmLibcGShadowTest, BothListsSet) {
  char line[] = "wheel:$6$hash:alice:alice,bob,carol";
  struct sgrp entry;
  ASSERT_TRUE(parse(line, &entry));
  ASSERT_STREQ(entry.sg_namp, "wheel");
  ASSERT_STREQ(entry.sg_passwd, "$6$hash");
  ASSERT_STREQ(entry.sg_adm[0], "alice");
  ASSERT_TRUE(entry.sg_adm[1] == nullptr);
  ASSERT_STREQ(entry.sg_mem[0], "alice");
  ASSERT_STREQ(entry.sg_mem[1], "bob");
  ASSERT_STREQ(entry.sg_mem[2], "carol");
  ASSERT_TRUE(entry.sg_mem[3] == nullptr);
}

TEST(LlvmLibcGShadowTest, EmptyListsAreEmptyNotAbsent) {
  char line[] = "root:*::";
  struct sgrp entry;
  ASSERT_TRUE(parse(line, &entry));
  ASSERT_STREQ(entry.sg_namp, "root");
  ASSERT_STREQ(entry.sg_passwd, "*");
  ASSERT_TRUE(entry.sg_adm != nullptr);
  ASSERT_TRUE(entry.sg_adm[0] == nullptr);
  ASSERT_TRUE(entry.sg_mem != nullptr);
  ASSERT_TRUE(entry.sg_mem[0] == nullptr);
}

TEST(LlvmLibcGShadowTest, MembersWithoutAdmins) {
  char line[] = "adm:!::alice,bob";
  struct sgrp entry;
  ASSERT_TRUE(parse(line, &entry));
  ASSERT_TRUE(entry.sg_adm[0] == nullptr);
  ASSERT_STREQ(entry.sg_mem[0], "alice");
  ASSERT_STREQ(entry.sg_mem[1], "bob");
  ASSERT_TRUE(entry.sg_mem[2] == nullptr);
}

TEST(LlvmLibcGShadowTest, MissingListsAreEmptyOnes) {
  // A line which stops after the password is still an entry; the two lists are
  // simply empty.
  char line[] = "group:x";
  struct sgrp entry;
  ASSERT_TRUE(parse(line, &entry));
  ASSERT_STREQ(entry.sg_namp, "group");
  ASSERT_TRUE(entry.sg_adm[0] == nullptr);
  ASSERT_TRUE(entry.sg_mem[0] == nullptr);

  char one_list[] = "h:x:a";
  ASSERT_TRUE(parse(one_list, &entry));
  ASSERT_STREQ(entry.sg_adm[0], "a");
  ASSERT_TRUE(entry.sg_mem[0] == nullptr);
}

TEST(LlvmLibcGShadowTest, MemberListRunsToTheEndOfTheLine) {
  // Nothing follows the member list, so a colon in it is part of a name
  // rather than the start of another field.
  char line[] = "g:x:a:b:extra";
  struct sgrp entry;
  ASSERT_TRUE(parse(line, &entry));
  ASSERT_STREQ(entry.sg_adm[0], "a");
  ASSERT_STREQ(entry.sg_mem[0], "b:extra");
  ASSERT_TRUE(entry.sg_mem[1] == nullptr);
}

TEST(LlvmLibcGShadowTest, EmptyNameIsAllowed) {
  char line[] = ":x::";
  struct sgrp entry;
  ASSERT_TRUE(parse(line, &entry));
  ASSERT_STREQ(entry.sg_namp, "");
}

TEST(LlvmLibcGShadowTest, SplitNamesRespectsTheRoomGiven) {
  char field[] = "a,b,c";
  char *out[4];
  ASSERT_TRUE(LIBC_NAMESPACE::gshadow::split_names(
      span<char>(field, sizeof(field)), out, 4));
  ASSERT_STREQ(out[0], "a");
  ASSERT_TRUE(out[3] == nullptr);

  // Three names and the terminating null do not fit in three slots.
  char again[] = "a,b,c";
  char *small[3];
  ASSERT_FALSE(LIBC_NAMESPACE::gshadow::split_names(
      span<char>(again, sizeof(again)), small, 3));
}
