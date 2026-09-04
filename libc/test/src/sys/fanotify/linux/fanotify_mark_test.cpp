//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for fanotify_mark.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/stdint_proxy.h"
#include "src/__support/CPP/scope.h"
#include "src/sys/fanotify/fanotify_init.h"
#include "src/sys/fanotify/fanotify_mark.h"
#include "src/unistd/close.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/ErrnoSetterMatcher.h"
#include "test/UnitTest/Test.h"

#include <linux/fanotify.h>

using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::any_of;
using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Fails;
using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Succeeds;
using LlvmLibcFanotifyMarkTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;

TEST_F(LlvmLibcFanotifyMarkTest, AddAndRemove) {
  int fd = LIBC_NAMESPACE::fanotify_init(
      FAN_CLASS_NOTIF | FAN_REPORT_FID | FAN_CLOEXEC, O_RDONLY);
  if (fd < 0) {
    // Unprivileged FID-mode fanotify requires Linux >= 5.13 and may be blocked
    // in restricted sandboxes.
    ASSERT_THAT(fd, Fails(any_of(EPERM, ENOSYS)));
    return;
  }
  LIBC_NAMESPACE::cpp::scope_exit close_fd(
      [&] { EXPECT_THAT(LIBC_NAMESPACE::close(fd), Succeeds(0)); });

  EXPECT_THAT(
      LIBC_NAMESPACE::fanotify_mark(fd, FAN_MARK_ADD, FAN_OPEN, AT_FDCWD, "."),
      Succeeds(0));
  EXPECT_THAT(LIBC_NAMESPACE::fanotify_mark(fd, FAN_MARK_REMOVE, FAN_OPEN,
                                            AT_FDCWD, "."),
              Succeeds(0));
  // The mask is 64 bits wide, so the kernel must see a flag in the top half.
  EXPECT_THAT(LIBC_NAMESPACE::fanotify_mark(fd, FAN_MARK_ADD, uint64_t{1} << 63,
                                            AT_FDCWD, "."),
              Fails(EINVAL));
}

TEST_F(LlvmLibcFanotifyMarkTest, InvalidFd) {
  EXPECT_THAT(
      LIBC_NAMESPACE::fanotify_mark(-1, FAN_MARK_ADD, FAN_OPEN, AT_FDCWD, "."),
      Fails(any_of(EBADF, ENOSYS)));
}
