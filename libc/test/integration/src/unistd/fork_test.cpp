//===-- Unittests for fork ------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "hdr/sys_resource_macros.h"
#include "hdr/types/struct_rlimit.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/gettid.h"
#include "src/__support/libc_errno.h"
#include "src/pthread/pthread_atfork.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/signal/raise.h"
#include "src/stdlib/exit.h"
#include "src/sys/resource/setrlimit.h"
#include "src/sys/wait/wait.h"
#include "src/sys/wait/wait4.h"
#include "src/sys/wait/waitid.h"
#include "src/sys/wait/waitpid.h"
#include "src/unistd/fork.h"
#include "src/unistd/gettid.h"

#include "test/IntegrationTest/test.h"

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

// The tests wait4 and waitpid are present as tests for those functions
// really and not for the fork function. They are here along with the tests
// for fork because it is convenient to invoke and test them after forking
// a child.

void fork_and_wait_normal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::internal::exit(0);
  ASSERT_TRUE(pid > 0);
  int status;
  pid_t cpid = LIBC_NAMESPACE::wait(&status);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_TRUE(WIFEXITED(status));
}

void fork_and_wait4_normal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::internal::exit(0);
  ASSERT_TRUE(pid > 0);
  int status;
  struct rusage usage;
  usage.ru_utime = {0, 0};
  usage.ru_stime = {0, 0};
  pid_t cpid = LIBC_NAMESPACE::wait4(pid, &status, 0, &usage);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_TRUE(WIFEXITED(status));
}

void fork_and_waitid_normal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::internal::exit(0);
  ASSERT_TRUE(pid > 0);
  siginfo_t info;
  info.si_pid = 0;
  info.si_status = 0;
  int ret =
      LIBC_NAMESPACE::waitid(P_PID, static_cast<id_t>(pid), &info, WEXITED);
  ASSERT_EQ(ret, 0);
  ASSERT_EQ(info.si_pid, pid);
  ASSERT_EQ(info.si_code, CLD_EXITED);
  ASSERT_EQ(info.si_status, 0);
}

void fork_and_waitpid_normal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::internal::exit(0);
  ASSERT_TRUE(pid > 0);
  int status;
  pid_t cpid = LIBC_NAMESPACE::waitpid(pid, &status, 0);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_TRUE(WIFEXITED(status));
}

void fork_and_wait_signal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::raise(SIGUSR1);
  ASSERT_TRUE(pid > 0);
  int status;
  pid_t cpid = LIBC_NAMESPACE::wait(&status);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_FALSE(WIFEXITED(status));
  ASSERT_TRUE(WTERMSIG(status) == SIGUSR1);
}

void fork_and_wait4_signal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::raise(SIGUSR1);
  ASSERT_TRUE(pid > 0);
  int status;
  struct rusage usage;
  usage.ru_utime = {0, 0};
  usage.ru_stime = {0, 0};
  pid_t cpid = LIBC_NAMESPACE::wait4(pid, &status, 0, &usage);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_FALSE(WIFEXITED(status));
  ASSERT_TRUE(WTERMSIG(status) == SIGUSR1);
}

void fork_and_waitid_signal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::raise(SIGUSR1);
  ASSERT_TRUE(pid > 0);
  siginfo_t info;
  info.si_pid = 0;
  info.si_status = 0;
  int ret =
      LIBC_NAMESPACE::waitid(P_PID, static_cast<id_t>(pid), &info, WEXITED);
  ASSERT_EQ(ret, 0);
  ASSERT_EQ(info.si_pid, pid);
  ASSERT_EQ(info.si_code, CLD_KILLED);
  ASSERT_EQ(info.si_status, SIGUSR1);
}

void fork_and_waitpid_signal_exit() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0)
    LIBC_NAMESPACE::raise(SIGUSR1);
  ASSERT_TRUE(pid > 0);
  int status;
  pid_t cpid = LIBC_NAMESPACE::waitpid(pid, &status, 0);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_FALSE(WIFEXITED(status));
  ASSERT_TRUE(WTERMSIG(status) == SIGUSR1);
}

static int prepare = 0;
static int parent = 0;
static int child = 0;
static constexpr int DONE = 0x600D;

static void prepare_cb() { prepare = DONE; }

static void parent_cb() { parent = DONE; }

static void child_cb() { child = DONE; }

void fork_with_atfork_callbacks() {
  ASSERT_EQ(LIBC_NAMESPACE::pthread_atfork(&prepare_cb, &parent_cb, &child_cb),
            0);
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0) {
    // Raise a signal from the child if unexpected at-fork
    // behavior is observed.
    if (child != DONE || prepare != DONE || parent == DONE)
      LIBC_NAMESPACE::raise(SIGUSR1);
    LIBC_NAMESPACE::internal::exit(0);
  }

  ASSERT_TRUE(pid > 0);
  int status;
  pid_t cpid = LIBC_NAMESPACE::waitpid(pid, &status, 0);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(prepare, DONE);
  ASSERT_EQ(parent, DONE);
  ASSERT_NE(child, DONE);
}

// The parent callbacks release what the prepare ones took, so they are due
// after a fork which failed too. The limit is lowered in a child of its own.
void failed_fork_runs_parent_callbacks() {
  pid_t pid = LIBC_NAMESPACE::fork();
  if (pid == 0) {
    struct rlimit none = {0, 0};
    if (LIBC_NAMESPACE::setrlimit(RLIMIT_NPROC, &none) != 0)
      LIBC_NAMESPACE::internal::exit(1);
    prepare = parent = 0;
    const pid_t second = LIBC_NAMESPACE::fork();
    // A privileged user is not held to the limit.
    if (second >= 0)
      LIBC_NAMESPACE::internal::exit(0);
    LIBC_NAMESPACE::internal::exit(prepare == DONE && parent == DONE ? 0 : 2);
  }
  ASSERT_TRUE(pid > 0);
  int status;
  ASSERT_EQ(LIBC_NAMESPACE::waitpid(pid, &status, 0), pid);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(WEXITSTATUS(status), 0);
  libc_errno = 0;
}

// Two threads forking at the same time. One holding the at-fork lock while
// the other forks used to leave that other one's child with the lock held by
// a thread which is not in it, and waiting for it to be given back. The
// prepare callback takes a while on purpose, so that the two overlap.
static volatile unsigned busy = 0;

static void slow_prepare_cb() {
  for (unsigned i = 0; i < 100000; ++i)
    busy += i;
}

static void *forking_thread(void *) {
  for (int i = 0; i < 20; ++i) {
    pid_t pid = LIBC_NAMESPACE::fork();
    if (pid == 0)
      LIBC_NAMESPACE::exit(0);
    if (pid < 0)
      return nullptr;
    int status;
    LIBC_NAMESPACE::waitpid(pid, &status, 0);
  }
  return nullptr;
}

void concurrent_forks() {
  ASSERT_EQ(LIBC_NAMESPACE::pthread_atfork(&slow_prepare_cb, nullptr, nullptr),
            0);
  constexpr int THREADS = 4;
  pthread_t threads[THREADS];
  for (int i = 0; i < THREADS; ++i)
    ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&threads[i], nullptr,
                                             forking_thread, nullptr),
              0);
  // Nothing to check but that this returns at all: the failure was a hang.
  for (int i = 0; i < THREADS; ++i)
    ASSERT_EQ(LIBC_NAMESPACE::pthread_join(threads[i], nullptr), 0);
}

void gettid_test() {
  // fork and verify tid is consistent with the syscall result.
  int pid = LIBC_NAMESPACE::fork();
  ASSERT_EQ(LIBC_NAMESPACE::gettid(), LIBC_NAMESPACE::linux_syscalls::gettid());
  if (pid == 0)
    LIBC_NAMESPACE::exit(0);
  // make sure child process exits normally
  int status;
  pid_t cpid = LIBC_NAMESPACE::waitpid(pid, &status, 0);
  ASSERT_TRUE(cpid > 0);
  ASSERT_EQ(cpid, pid);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(WEXITSTATUS(status), 0);
}

TEST_MAIN([[maybe_unused]] int argc, [[maybe_unused]] char **argv,
          [[maybe_unused]] char **envp) {
  gettid_test();
  fork_and_wait_normal_exit();
  fork_and_wait4_normal_exit();
  fork_and_waitid_normal_exit();
  fork_and_waitpid_normal_exit();
  fork_and_wait_signal_exit();
  fork_and_wait4_signal_exit();
  fork_and_waitid_signal_exit();
  fork_and_waitpid_signal_exit();
  fork_with_atfork_callbacks();
  failed_fork_runs_parent_callbacks();
  concurrent_forks();
  return 0;
}
