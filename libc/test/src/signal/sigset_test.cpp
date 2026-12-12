//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests for sighold, sigrelse, sigignore, sigpause and sigset
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "hdr/types/struct_sigaction.h"
#include "src/signal/raise.h"
#include "src/signal/sigaction.h"
#include "src/signal/sighold.h"
#include "src/signal/sigignore.h"
#include "src/signal/sigismember.h"
#include "src/signal/sigpause.h"
#include "src/signal/sigprocmask.h"
#include "src/signal/sigrelse.h"
#include "src/signal/sigset.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/ErrnoSetterMatcher.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Fails;
using LIBC_NAMESPACE::testing::ErrnoSetterMatcher::Succeeds;

static volatile int caught;

static void count_signal(int) { caught = caught + 1; }

static bool is_blocked(int signum) {
  sigset_t mask;
  return LIBC_NAMESPACE::sigprocmask(SIG_BLOCK, nullptr, &mask) == 0 &&
         LIBC_NAMESPACE::sigismember(&mask, signum) == 1;
}

class LlvmLibcSigsetTest : public LIBC_NAMESPACE::testing::ErrnoCheckingTest {
  struct sigaction old_action{};
  sigset_t old_mask{};

public:
  void SetUp() override {
    ErrnoCheckingTest::SetUp();
    caught = 0;
    ASSERT_THAT(LIBC_NAMESPACE::sigprocmask(SIG_BLOCK, nullptr, &old_mask),
                Succeeds());
    ASSERT_THAT(LIBC_NAMESPACE::sigaction(SIGUSR1, nullptr, &old_action),
                Succeeds());
  }

  void TearDown() override {
    LIBC_NAMESPACE::sigaction(SIGUSR1, &old_action, nullptr);
    LIBC_NAMESPACE::sigprocmask(SIG_SETMASK, &old_mask, nullptr);
    ErrnoCheckingTest::TearDown();
  }
};

TEST_F(LlvmLibcSigsetTest, AHeldSignalWaitsUntilItIsReleased) {
  ASSERT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, count_signal) != SIG_ERR);
  ASSERT_THAT(LIBC_NAMESPACE::sighold(SIGUSR1), Succeeds());
  EXPECT_TRUE(is_blocked(SIGUSR1));
  ASSERT_THAT(LIBC_NAMESPACE::raise(SIGUSR1), Succeeds());
  EXPECT_EQ(int(caught), 0);
  ASSERT_THAT(LIBC_NAMESPACE::sigrelse(SIGUSR1), Succeeds());
  EXPECT_EQ(int(caught), 1);
  EXPECT_FALSE(is_blocked(SIGUSR1));
}

TEST_F(LlvmLibcSigsetTest, SigsetReportsWhatWasThereBefore) {
  ASSERT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, count_signal) != SIG_ERR);
  EXPECT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, SIG_HOLD) == count_signal);
  EXPECT_TRUE(is_blocked(SIGUSR1));
  // Holding it left the handler in place, and setting one releases it.
  EXPECT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, SIG_IGN) == SIG_HOLD);
  EXPECT_FALSE(is_blocked(SIGUSR1));
  EXPECT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, count_signal) == SIG_IGN);
}

TEST_F(LlvmLibcSigsetTest, AnIgnoredSignalDoesNothing) {
  ASSERT_THAT(LIBC_NAMESPACE::sigignore(SIGUSR1), Succeeds());
  ASSERT_THAT(LIBC_NAMESPACE::raise(SIGUSR1), Succeeds());
  EXPECT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, SIG_IGN) == SIG_IGN);
}

TEST_F(LlvmLibcSigsetTest, SigpauseWaitsForTheSignalItNames) {
  ASSERT_TRUE(LIBC_NAMESPACE::sigset(SIGUSR1, count_signal) != SIG_ERR);
  ASSERT_THAT(LIBC_NAMESPACE::sighold(SIGUSR1), Succeeds());
  ASSERT_THAT(LIBC_NAMESPACE::raise(SIGUSR1), Succeeds());
  EXPECT_THAT(LIBC_NAMESPACE::sigpause(SIGUSR1), Fails(EINTR));
  EXPECT_EQ(int(caught), 1);
  EXPECT_TRUE(is_blocked(SIGUSR1));
}

TEST_F(LlvmLibcSigsetTest, InvalidSignalsAreRefused) {
  EXPECT_THAT(LIBC_NAMESPACE::sighold(0), Fails(EINVAL));
  EXPECT_THAT(LIBC_NAMESPACE::sigrelse(NSIG), Fails(EINVAL));
  EXPECT_THAT(LIBC_NAMESPACE::sigignore(-1), Fails(EINVAL));
  EXPECT_THAT(LIBC_NAMESPACE::sigignore(SIGKILL), Fails(EINVAL));
  EXPECT_THAT(LIBC_NAMESPACE::sigpause(0), Fails(EINVAL));
  EXPECT_TRUE(LIBC_NAMESPACE::sigset(0, SIG_IGN) == SIG_ERR);
  ASSERT_ERRNO_EQ(EINVAL);
}
