//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for __llvm_libc_early_init
///
//===----------------------------------------------------------------------===//

#include "src/compat/__llvm_libc_early_init.h"
#include "src/compat/progname.h"
#include "src/dlfcn/dl_internal.h"
#include "src/errno/program_invocation_name.h"
#include "src/errno/program_invocation_short_name.h"
#include "src/pthread/pthread_self.h"
#include "src/unistd/environ.h"
#include "test/UnitTest/Test.h"

namespace {

// Puts back what the call changed, so the rest of the process is unaffected.
struct Restore {
  char **environment = LIBC_NAMESPACE::environ;
  int argc = LIBC_NAMESPACE::dl::program_argc;
  char **argv = LIBC_NAMESPACE::dl::program_argv;
  char *name = LIBC_NAMESPACE::program_invocation_name;
  char *short_name = LIBC_NAMESPACE::program_invocation_short_name;
  char *progname = LIBC_NAMESPACE::__progname;
  char *progname_full = LIBC_NAMESPACE::__progname_full;
  ~Restore() {
    LIBC_NAMESPACE::__progname = progname;
    LIBC_NAMESPACE::__progname_full = progname_full;
    LIBC_NAMESPACE::environ = environment;
    LIBC_NAMESPACE::dl::program_argc = argc;
    LIBC_NAMESPACE::dl::program_argv = argv;
    LIBC_NAMESPACE::program_invocation_name = name;
    LIBC_NAMESPACE::program_invocation_short_name = short_name;
  }
};

} // namespace

TEST(LlvmLibcEarlyInitTest, TakesTheEnvironmentAndTheProgramName) {
  Restore restore;
  char program[] = "/usr/bin/prog";
  char variable[] = "FIRST=1";
  char *argv[] = {program, nullptr};
  char *envp[] = {variable, nullptr};

  ASSERT_EQ(LIBC_NAMESPACE::__llvm_libc_early_init(1, argv, envp, nullptr), 0);

  ASSERT_TRUE(LIBC_NAMESPACE::environ == envp);
  ASSERT_TRUE(LIBC_NAMESPACE::program_invocation_name == program);
  // The short name is the last component.
  ASSERT_TRUE(LIBC_NAMESPACE::program_invocation_short_name == program + 9);
  ASSERT_EQ(LIBC_NAMESPACE::dl::program_argc, 1);
  ASSERT_TRUE(LIBC_NAMESPACE::dl::program_argv == argv);
}

// A loader may have nothing to say about some of it, and a second call must
// not undo the first.
TEST(LlvmLibcEarlyInitTest, LeavesWhatIsNotGivenAlone) {
  Restore restore;
  char program[] = "prog";
  char *argv[] = {program, nullptr};
  char *envp[] = {nullptr};
  ASSERT_EQ(LIBC_NAMESPACE::__llvm_libc_early_init(1, argv, envp, nullptr), 0);

  ASSERT_EQ(
      LIBC_NAMESPACE::__llvm_libc_early_init(0, nullptr, nullptr, nullptr), 0);
  ASSERT_TRUE(LIBC_NAMESPACE::environ == envp);
  ASSERT_TRUE(LIBC_NAMESPACE::program_invocation_name == program);
  ASSERT_TRUE(LIBC_NAMESPACE::dl::program_argv == argv);
}

// An initialiser may ask which thread it is on, and a thread libc has not
// described has nothing to answer with.
TEST(LlvmLibcEarlyInitTest, DescribesTheMainThread) {
  Restore restore;
  ASSERT_EQ(
      LIBC_NAMESPACE::__llvm_libc_early_init(0, nullptr, nullptr, nullptr), 0);
  ASSERT_TRUE(LIBC_NAMESPACE::pthread_self() != 0);
}
