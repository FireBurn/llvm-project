//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Integration test for credential changes in a process with threads.
///
//===----------------------------------------------------------------------===//

#include "hdr/types/struct_timespec.h"
#include "src/__support/CPP/atomic.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getuid.h"
#include "src/__support/macros/properties/os.h"
#include "src/__support/threads/linux/setxid.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_exit.h"
#include "src/pthread/pthread_join.h"
#include "src/signal/kill.h"
#include "src/signal/pthread_kill.h"
#include "src/signal/pthread_sigmask.h"
#include "src/signal/sigdelset.h"
#include "src/signal/sigfillset.h"
#include "src/signal/signal.h"
#include "src/signal/sigsuspend.h"
#include "src/sys/wait/waitpid.h"
#include "src/time/nanosleep.h"
#include "src/unistd/_exit.h"
#include "src/unistd/alarm.h"
#include "src/unistd/fork.h"
#include "src/unistd/geteuid.h"
#include "src/unistd/setresgid.h"
#include "src/unistd/setresuid.h"
#include "src/unistd/setreuid.h"
#include "test/IntegrationTest/test.h"

#include <pthread.h>
#include <signal.h>
#include <sys/wait.h>

constexpr int THREADS = 8;
constexpr uid_t NOBODY = 65534;

static LIBC_NAMESPACE::cpp::Atomic<int> started(0);
static LIBC_NAMESPACE::cpp::Atomic<int> stop(0);

static void *worker(void *arg) {
  // One thread blocks every signal it can, which must not keep it from
  // taking part.
  if (arg != nullptr) {
    sigset_t all;
    LIBC_NAMESPACE::sigfillset(&all);
    LIBC_NAMESPACE::pthread_sigmask(SIG_BLOCK, &all, nullptr);
  }
  started.fetch_add(1);
  while (!stop.load())
    ;
  // The credentials of this thread, which the kernel keeps per thread.
  return reinterpret_cast<void *>(
      static_cast<long>(LIBC_NAMESPACE::linux_syscalls::getuid()));
}

static void ignore(int) {}

// Every signal but one stays blocked for as long as this waits, and the one
// used here must not be among them.
static void *wait_with_signals_blocked(void *) {
  sigset_t all;
  LIBC_NAMESPACE::sigfillset(&all);
  LIBC_NAMESPACE::pthread_sigmask(SIG_BLOCK, &all, nullptr);
  LIBC_NAMESPACE::sigdelset(&all, SIGUSR1);
  started.fetch_add(1);
  LIBC_NAMESPACE::sigsuspend(&all);
  return nullptr;
}

static void change_during_sigsuspend() {
  LIBC_NAMESPACE::signal(SIGUSR1, ignore);
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           wait_with_signals_blocked, nullptr),
            0);
  while (started.load() == 0)
    ;
  // Long enough for the thread to be in the call.
  timespec moment = {0, 50'000'000};
  LIBC_NAMESPACE::nanosleep(&moment, nullptr);
  ASSERT_EQ(
      LIBC_NAMESPACE::setreuid(static_cast<uid_t>(-1), static_cast<uid_t>(-1)),
      0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_kill(thread, SIGUSR1), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, nullptr), 0);
  started.store(0);
}

static void *change_after_the_first_thread_exits(void *) {
  // Long enough for the first thread to have exited.
  timespec moment = {0, 100'000'000};
  LIBC_NAMESPACE::nanosleep(&moment, nullptr);
  int result =
      LIBC_NAMESPACE::setreuid(static_cast<uid_t>(-1), static_cast<uid_t>(-1));
  LIBC_NAMESPACE::_exit(result == 0 ? 0 : 1);
}

static void expect_success(pid_t child) {
  int status = -1;
  ASSERT_EQ(LIBC_NAMESPACE::waitpid(child, &status, 0), child);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(WEXITSTATUS(status), 0);
}

// The first thread stays in /proc/self/task as a zombie and never answers.
static void change_without_the_first_thread() {
  pid_t child = LIBC_NAMESPACE::fork();
  ASSERT_TRUE(child >= 0);
  if (child == 0) {
    LIBC_NAMESPACE::alarm(20);
    pthread_t thread;
    if (LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                       change_after_the_first_thread_exits,
                                       nullptr) != 0)
      LIBC_NAMESPACE::_exit(2);
    LIBC_NAMESPACE::pthread_exit(nullptr);
  }
  expect_success(child);
}

// A thread that is not in the child may hold the lock when fork is called.
static void change_after_fork_with_the_lock_held() {
  LIBC_NAMESPACE::internal::thread_creation_lock.lock();
  pid_t child = LIBC_NAMESPACE::fork();
  if (child == 0) {
    LIBC_NAMESPACE::alarm(20);
    int result = LIBC_NAMESPACE::setreuid(static_cast<uid_t>(-1),
                                          static_cast<uid_t>(-1));
    LIBC_NAMESPACE::_exit(result == 0 ? 0 : 1);
  }
  LIBC_NAMESPACE::internal::thread_creation_lock.unlock();
  ASSERT_TRUE(child >= 0);
  expect_success(child);
}

static void *change_many_times(void *arg) {
  // The kernel lets a thread block the signal that asks it to take part, as
  // the mask of a signal handler can. sigprocmask would not.
  if (arg != nullptr && !LIBC_NAMESPACE::signals::block_all().has_value())
    return reinterpret_cast<void *>(1);
  for (int i = 0; i < 200; ++i)
    if (LIBC_NAMESPACE::setreuid(static_cast<uid_t>(-1),
                                 static_cast<uid_t>(-1)) != 0)
      return reinterpret_cast<void *>(1);
  return nullptr;
}

// A thread which waits its turn has to answer the thread whose turn it is.
static void change_from_several_threads_at_once() {
  pid_t child = LIBC_NAMESPACE::fork();
  ASSERT_TRUE(child >= 0);
  if (child == 0) {
    pthread_t threads[3];
    for (pthread_t &thread : threads)
      if (LIBC_NAMESPACE::pthread_create(&thread, nullptr, change_many_times,
                                         &thread == threads ? &thread
                                                            : nullptr) != 0)
        LIBC_NAMESPACE::_exit(2);
    bool failed = change_many_times(nullptr) != nullptr;
    for (pthread_t &thread : threads) {
      void *result = nullptr;
      if (LIBC_NAMESPACE::pthread_join(thread, &result) != 0 ||
          result != nullptr)
        failed = true;
    }
    LIBC_NAMESPACE::_exit(failed ? 1 : 0);
  }
  // Threads that wait for each other have every signal blocked, so an alarm
  // in the child would not end them.
  int status = -1;
  pid_t done = 0;
  for (int tenths = 0; tenths < 200 && done == 0; ++tenths) {
    done = LIBC_NAMESPACE::waitpid(child, &status, WNOHANG);
    if (done == 0) {
      timespec moment = {0, 100'000'000};
      LIBC_NAMESPACE::nanosleep(&moment, nullptr);
    }
  }
  if (done == 0) {
    LIBC_NAMESPACE::kill(child, SIGKILL);
    LIBC_NAMESPACE::waitpid(child, &status, 0);
  }
  ASSERT_EQ(done, child);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(WEXITSTATUS(status), 0);
}

TEST_MAIN() {
  change_after_fork_with_the_lock_held();
  change_from_several_threads_at_once();
  change_without_the_first_thread();
  change_during_sigsuspend();

  pthread_t threads[THREADS];
  for (int i = 0; i < THREADS; ++i)
    ASSERT_EQ(LIBC_NAMESPACE::pthread_create(
                  &threads[i], nullptr, worker,
                  i == 0 ? reinterpret_cast<void *>(1) : nullptr),
              0);
  while (started.load() != THREADS)
    ;

  // Changing nothing still goes to every thread that a change goes to, and
  // comes back.
  ASSERT_EQ(
      LIBC_NAMESPACE::setreuid(static_cast<uid_t>(-1), static_cast<uid_t>(-1)),
      0);

  // On Android the other threads keep the credentials they had.
#ifdef LIBC_TARGET_OS_IS_ANDROID
  const long worker_uid =
      static_cast<long>(LIBC_NAMESPACE::linux_syscalls::getuid());
#else
  constexpr long worker_uid = NOBODY;
#endif
  bool privileged = LIBC_NAMESPACE::geteuid() == 0;
  if (privileged) {
    ASSERT_EQ(LIBC_NAMESPACE::setresgid(NOBODY, NOBODY, NOBODY), 0);
    ASSERT_EQ(LIBC_NAMESPACE::setresuid(NOBODY, NOBODY, NOBODY), 0);
    ASSERT_EQ(static_cast<long>(LIBC_NAMESPACE::linux_syscalls::getuid()),
              static_cast<long>(NOBODY));
  }

  stop.store(1);
  for (int i = 0; i < THREADS; ++i) {
    void *uid;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_join(threads[i], &uid), 0);
    if (privileged)
      ASSERT_EQ(reinterpret_cast<long>(uid), worker_uid);
  }
  return 0;
}
