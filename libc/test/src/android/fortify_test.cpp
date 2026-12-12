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
#include "src/android/__getcwd_chk.h"
#include "src/android/__memchr_chk.h"
#include "src/android/__memcpy_chk.h"
#include "src/android/__memmove_chk.h"
#include "src/android/__mempcpy_chk.h"
#include "src/android/__memrchr_chk.h"
#include "src/android/__memset_chk.h"
#include "src/android/__poll_chk.h"
#include "src/android/__ppoll_chk.h"
#include "src/android/__pread64_chk.h"
#include "src/android/__pread_chk.h"
#include "src/android/__pwrite_chk.h"
#include "src/android/__readlink_chk.h"
#include "src/android/__readlinkat_chk.h"
#include "src/android/__snprintf_chk.h"
#include "src/android/__sprintf_chk.h"
#include "src/android/__stpcpy_chk.h"
#include "src/android/__stpncpy_chk.h"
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
#include "src/android/__write_chk.h"
#include "src/android/android_unsafe_frame_pointer_chase.h"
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

TEST(LlvmLibcFortifyTest, MemoryFunctionsWorkWithinBounds) {
  char buf[8];
  LIBC_NAMESPACE::__memset_chk(buf, 'a', sizeof(buf), sizeof(buf));
  EXPECT_EQ(buf[7], 'a');
  EXPECT_TRUE(LIBC_NAMESPACE::__mempcpy_chk(buf, "bcb", 3, sizeof(buf)) ==
              buf + 3);
  EXPECT_TRUE(LIBC_NAMESPACE::__memchr_chk(buf, 'b', 8, sizeof(buf)) == buf);
  EXPECT_TRUE(LIBC_NAMESPACE::__memrchr_chk(buf, 'b', 8, sizeof(buf)) ==
              buf + 2);
  LIBC_NAMESPACE::__memmove_chk(buf + 1, buf, 3, sizeof(buf) - 1);
  EXPECT_EQ(buf[1], 'b');
  EXPECT_EQ(buf[2], 'c');
}

TEST(LlvmLibcFortifyTest, StringFunctionsWorkWithinBounds) {
  char buf[8];
  EXPECT_TRUE(LIBC_NAMESPACE::__stpcpy_chk(buf, "abc", sizeof(buf)) == buf + 3);
  EXPECT_TRUE(LIBC_NAMESPACE::__stpncpy_chk(buf, "de", 8, sizeof(buf)) ==
              buf + 2);
  EXPECT_EQ(LIBC_NAMESPACE::__strlcpy_chk(buf, "abc", 8, sizeof(buf)),
            size_t(3));
  EXPECT_EQ(LIBC_NAMESPACE::__strlcat_chk(buf, "defghi", 8, sizeof(buf)),
            size_t(9));
  EXPECT_STREQ(buf, "abcdefg");
  EXPECT_EQ(
      LIBC_NAMESPACE::__snprintf_chk(buf, sizeof(buf), 0, sizeof(buf), "%d", 5),
      1);
  EXPECT_STREQ(buf, "5");
  EXPECT_EQ(LIBC_NAMESPACE::__sprintf_chk(buf, 0, sizeof(buf), "%d", 67), 2);
  EXPECT_STREQ(buf, "67");
}

TEST(LlvmLibcFortifyTest, SystemCallsWorkWithinBounds) {
  char buf[8];
  EXPECT_EQ(LIBC_NAMESPACE::__pread_chk(-1, buf, 8, 0, sizeof(buf)),
            ssize_t(-1));
  EXPECT_EQ(LIBC_NAMESPACE::__pread64_chk(-1, buf, 8, 0, sizeof(buf)),
            ssize_t(-1));
  EXPECT_EQ(LIBC_NAMESPACE::__pwrite_chk(-1, buf, 8, 0, sizeof(buf)),
            ssize_t(-1));
  EXPECT_EQ(LIBC_NAMESPACE::__write_chk(-1, buf, 8, sizeof(buf)), ssize_t(-1));
  EXPECT_EQ(LIBC_NAMESPACE::__readlink_chk("", buf, 8, sizeof(buf)),
            ssize_t(-1));
  EXPECT_EQ(LIBC_NAMESPACE::__readlinkat_chk(-1, "x", buf, 8, sizeof(buf)),
            ssize_t(-1));
  char path[4096];
  EXPECT_TRUE(LIBC_NAMESPACE::__getcwd_chk(path, sizeof(path), sizeof(path)) ==
              path);

  struct pollfd fds = {-1, 0, 0};
  EXPECT_EQ(LIBC_NAMESPACE::__poll_chk(&fds, 1, 0, sizeof(fds)), 0);
  struct timespec now = {};
  EXPECT_EQ(LIBC_NAMESPACE::__ppoll_chk(&fds, 1, &now, nullptr, sizeof(fds)),
            0);
  LIBC_NAMESPACE::libc_errno = 0;
}

TEST(LlvmLibcFortifyTest, MemoryOverflowsAbort) {
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__memset_chk(buf, 0, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__mempcpy_chk(buf, "abcde", 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__memmove_chk(buf, "abcde", 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__memchr_chk(buf, 0, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__memrchr_chk(buf, 0, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
}

TEST(LlvmLibcFortifyTest, StringOverflowsAbort) {
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__stpcpy_chk(buf, "abcd", sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__stpncpy_chk(buf, "a", 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__strlcpy_chk(buf, "a", 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__strlcat_chk(buf, "a", 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__snprintf_chk(buf, 5, 0, sizeof(buf), "a");
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__sprintf_chk(buf, 0, sizeof(buf), "abcd");
      },
      WITH_SIGNAL(SIGABRT));
}

TEST(LlvmLibcFortifyTest, SystemCallOverflowsAbort) {
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__pread_chk(-1, buf, 5, 0, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__pread64_chk(-1, buf, 5, 0, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__pwrite_chk(-1, buf, 5, 0, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__write_chk(-1, buf, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__readlink_chk("/", buf, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__readlinkat_chk(-1, "/", buf, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        char buf[4] = {};
        LIBC_NAMESPACE::__getcwd_chk(buf, 5, sizeof(buf));
      },
      WITH_SIGNAL(SIGABRT));
}

TEST(LlvmLibcFortifyTest, PollingMoreThanTheArrayHoldsAborts) {
  EXPECT_DEATH(
      [] {
        struct pollfd fds{};
        LIBC_NAMESPACE::__poll_chk(&fds, 2, 0, sizeof(fds));
      },
      WITH_SIGNAL(SIGABRT));
  EXPECT_DEATH(
      [] {
        struct pollfd fds{};
        LIBC_NAMESPACE::__ppoll_chk(&fds, 2, nullptr, nullptr, sizeof(fds));
      },
      WITH_SIGNAL(SIGABRT));
}

TEST(LlvmLibcFortifyTest, FrameChaseFillsNoMoreThanItIsGiven) {
  uintptr_t frames[2] = {0, 0};
  EXPECT_GE(LIBC_NAMESPACE::android_unsafe_frame_pointer_chase(frames, 1),
            size_t(1));
  EXPECT_NE(frames[0], uintptr_t(0));
  EXPECT_EQ(frames[1], uintptr_t(0));
}
