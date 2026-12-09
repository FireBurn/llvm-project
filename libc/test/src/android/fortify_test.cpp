//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the _FORTIFY_SOURCE entry points.
///
//===----------------------------------------------------------------------===//

#include "hdr/signal_macros.h"
#include "hdr/types/fd_set.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_pollfd.h"
#include "hdr/types/struct_timespec.h"
#include "src/__support/libc_errno.h"
#include "src/android/__FD_CLR_chk.h"
#include "src/android/__FD_ISSET_chk.h"
#include "src/android/__FD_SET_chk.h"
#include "src/android/__memcpy_chk.h"
#include "src/android/__strcat_chk.h"
#include "src/android/__strchr_chk.h"
#include "src/android/__strcpy_chk.h"
#include "src/android/__strlcat_chk.h"
#include "src/android/__strlcpy_chk.h"
#include "src/android/__strlen_chk.h"
#include "src/android/__strncat_chk.h"
#include "src/android/__strncpy_chk2.h"
#include "src/android/__strrchr_chk.h"
#include "src/android/__umask_chk.h"
#include "src/android/__vsprintf_chk.h"
#include "test/UnitTest/Test.h"

#include <stdarg.h>
#include <stdint.h>

static int call_vsprintf(char *dst, size_t len, const char *format, ...) {
  va_list args;
  va_start(args, format);
  int result = LIBC_NAMESPACE::__vsprintf_chk(dst, 0, len, format, args);
  va_end(args);
  return result;
}

TEST(LlvmLibcFortifyTest, ExactFitIsAllowed) {
  char buf[4];
  LIBC_NAMESPACE::__strcpy_chk(buf, "abc", sizeof(buf));
  EXPECT_STREQ(buf, "abc");
  EXPECT_EQ(LIBC_NAMESPACE::__strlen_chk(buf, sizeof(buf)), size_t(3));
  EXPECT_EQ(LIBC_NAMESPACE::__strrchr_chk(buf, 'c', sizeof(buf)), buf + 2);
  EXPECT_EQ(LIBC_NAMESPACE::__strchr_chk(buf, 'z', sizeof(buf)),
            static_cast<char *>(nullptr));
  buf[1] = '\0';
  LIBC_NAMESPACE::__strcat_chk(buf, "bc", sizeof(buf));
  EXPECT_STREQ(buf, "abc");
  buf[1] = '\0';
  LIBC_NAMESPACE::__strncat_chk(buf, "bcdef", 2, sizeof(buf));
  EXPECT_STREQ(buf, "abc");
  EXPECT_EQ(call_vsprintf(buf, sizeof(buf), "%d", 123), 3);
  EXPECT_STREQ(buf, "123");
  EXPECT_EQ(call_vsprintf(buf, SIZE_MAX, "%d", 42), 2);
}

TEST(LlvmLibcFortifyTest, StrncpyPadsAndStopsAtTheSource) {
  char buf[6] = {'x', 'x', 'x', 'x', 'x', 'x'};
  LIBC_NAMESPACE::__strncpy_chk2(buf, "ab", 5, sizeof(buf), 3);
  EXPECT_EQ(buf[2], '\0');
  EXPECT_EQ(buf[4], '\0');
  EXPECT_EQ(buf[5], 'x');
}

TEST(LlvmLibcFortifyTest, FdSet) {
  fd_set set = {};
  LIBC_NAMESPACE::__FD_SET_chk(70, &set, sizeof(set));
  EXPECT_EQ(LIBC_NAMESPACE::__FD_ISSET_chk(70, &set, sizeof(set)), 1);
  EXPECT_EQ(LIBC_NAMESPACE::__FD_ISSET_chk(6, &set, sizeof(set)), 0);
  LIBC_NAMESPACE::__FD_CLR_chk(70, &set, sizeof(set));
  EXPECT_EQ(LIBC_NAMESPACE::__FD_ISSET_chk(70, &set, sizeof(set)), 0);
}

TEST(LlvmLibcFortifyTest, OverflowsAbort) {
  EXPECT_DEATH(
      [] {
        char dst[4];
        LIBC_NAMESPACE::__memcpy_chk(dst, "abcdef", 6, sizeof(dst));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char dst[4];
        LIBC_NAMESPACE::__strcpy_chk(dst, "abcd", sizeof(dst));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char dst[4] = "ab";
        LIBC_NAMESPACE::__strncat_chk(dst, "cd", 2, sizeof(dst));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char s[2];
        s[0] = 'a';
        s[1] = 'b';
        LIBC_NAMESPACE::__strlen_chk(s, sizeof(s));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        fd_set set = {};
        LIBC_NAMESPACE::__FD_SET_chk(-1, &set, sizeof(set));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH([] { LIBC_NAMESPACE::__umask_chk(01000); },
               WITH_SIGNAL(SIGABRT));
}
