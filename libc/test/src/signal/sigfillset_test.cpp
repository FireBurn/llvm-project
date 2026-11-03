//===-- Unittests for sigfillset ------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "src/signal/raise.h"
#include "src/signal/sigfillset.h"
#include "src/signal/sigismember.h"
#include "src/signal/sigprocmask.h"
#include "test/UnitTest/ErrnoSetterMatcher.h"
#include "test/UnitTest/Test.h"

TEST(LlvmLibcSigfillset, Invalid) {
  using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Fails;
  EXPECT_THAT(LIBC_NAMESPACE::sigfillset(nullptr), Fails(EINVAL));
}

#ifdef __linux__
// Blocking or waiting for these would keep a cancellation or a change of
// credentials from reaching the thread.
TEST(LlvmLibcSigfillset, LeavesOutTheSignalsOfTheLibrary) {
  using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Succeeds;
  sigset_t set;
  ASSERT_THAT(LIBC_NAMESPACE::sigfillset(&set), Succeeds());
  for (int signal = 1; signal < NSIG; ++signal)
    EXPECT_EQ(LIBC_NAMESPACE::sigismember(&set, signal),
              signal > SIGSYS && signal < SIGRTMIN ? 0 : 1);
}
#endif

TEST(LlvmLibcSigfillset, BlocksAll) {
  using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Succeeds;
  sigset_t set;
  EXPECT_THAT(LIBC_NAMESPACE::sigfillset(&set), Succeeds());
  EXPECT_THAT(LIBC_NAMESPACE::sigprocmask(SIG_SETMASK, &set, nullptr),
              Succeeds());
  EXPECT_EXITS(
      [] {
        LIBC_NAMESPACE::raise(SIGUSR1);
#ifdef SIGRTMAX
        LIBC_NAMESPACE::raise(SIGRTMAX);
#endif
      },
      0);
}
