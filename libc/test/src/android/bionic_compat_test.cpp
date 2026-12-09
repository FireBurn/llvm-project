//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for small bionic entry points.
///
//===----------------------------------------------------------------------===//

#include "src/android/__cmsg_nxthdr.h"
#include "src/android/__gnu_basename.h"
#include "src/android/__isnormalf.h"
#include "src/android/__signbitf.h"
#include "src/android/_ctype_.h"
#include "src/ctype/isalpha.h"
#include "src/ctype/isblank.h"
#include "src/ctype/iscntrl.h"
#include "src/ctype/isdigit.h"
#include "src/ctype/islower.h"
#include "src/ctype/ispunct.h"
#include "src/ctype/isspace.h"
#include "src/ctype/isupper.h"
#include "src/ctype/isxdigit.h"
#include "test/UnitTest/Test.h"

TEST(LlvmLibcBionicCompatTest, CtypeTableAgreesWithTheFunctions) {
  const char *table = LIBC_NAMESPACE::_ctype_;
  EXPECT_EQ(table[0], '\0'); // EOF
  for (int c = 0; c < 256; ++c) {
    const unsigned bits = static_cast<unsigned char>(table[c + 1]);
    EXPECT_EQ((bits & 0x01) != 0, LIBC_NAMESPACE::isupper(c) != 0);
    EXPECT_EQ((bits & 0x02) != 0, LIBC_NAMESPACE::islower(c) != 0);
    EXPECT_EQ((bits & 0x04) != 0, LIBC_NAMESPACE::isdigit(c) != 0);
    EXPECT_EQ((bits & 0x08) != 0, LIBC_NAMESPACE::isspace(c) != 0);
    EXPECT_EQ((bits & 0x10) != 0, LIBC_NAMESPACE::ispunct(c) != 0);
    EXPECT_EQ((bits & 0x20) != 0, LIBC_NAMESPACE::iscntrl(c) != 0);
    EXPECT_EQ((bits & 0x44) != 0, LIBC_NAMESPACE::isxdigit(c) != 0);
    // bionic marks only the space itself with the blank bit.
    EXPECT_EQ((bits & 0x80) != 0, c == ' ');
  }
}

TEST(LlvmLibcBionicCompatTest, Basename) {
  EXPECT_STREQ(LIBC_NAMESPACE::__gnu_basename("/a/b/c"), "c");
  EXPECT_STREQ(LIBC_NAMESPACE::__gnu_basename("c"), "c");
  EXPECT_STREQ(LIBC_NAMESPACE::__gnu_basename("a/"), "");
}

TEST(LlvmLibcBionicCompatTest, Classification) {
  EXPECT_TRUE(LIBC_NAMESPACE::__isnormalf(1.0f) != 0);
  EXPECT_TRUE(LIBC_NAMESPACE::__isnormalf(0.0f) == 0);
  EXPECT_TRUE(LIBC_NAMESPACE::__signbitf(-0.0f) != 0);
  EXPECT_TRUE(LIBC_NAMESPACE::__signbitf(1.0f) == 0);
}

TEST(LlvmLibcBionicCompatTest, NextControlMessage) {
  alignas(struct cmsghdr) char buffer[64] = {};
  struct msghdr msg = {};
  msg.msg_control = buffer;
  msg.msg_controllen = sizeof(buffer);
  auto *first = reinterpret_cast<struct cmsghdr *>(buffer);
  first->cmsg_len = sizeof(struct cmsghdr) + 1;
  struct cmsghdr *next = LIBC_NAMESPACE::__cmsg_nxthdr(&msg, first);
  EXPECT_EQ(reinterpret_cast<char *>(next), buffer + 24);
  next->cmsg_len = sizeof(buffer) - 24;
  EXPECT_EQ(LIBC_NAMESPACE::__cmsg_nxthdr(&msg, next),
            static_cast<struct cmsghdr *>(nullptr));
}
