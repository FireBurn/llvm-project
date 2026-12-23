//===-- Tests for pthread_mutex_t -----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/stdint_proxy.h" // uintptr_t
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/pthread/pthread_mutex_destroy.h"
#include "src/pthread/pthread_mutex_init.h"
#include "src/pthread/pthread_mutex_lock.h"
#include "src/pthread/pthread_mutex_timedlock.h"
#include "src/pthread/pthread_mutex_trylock.h"
#include "src/pthread/pthread_mutex_unlock.h"
#include "src/pthread/pthread_mutexattr_destroy.h"
#include "src/pthread/pthread_mutexattr_init.h"
#include "src/pthread/pthread_mutexattr_setprotocol.h"
#include "src/pthread/pthread_mutexattr_settype.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/time/clock_gettime.h"
#include "test/IntegrationTest/test.h"

#include <pthread.h>

constexpr int START = 0;
constexpr int MAX = 10000;

static pthread_mutex_t snapshot_mutex(const void *mutex_storage) {
  pthread_mutex_t snapshot;
  // The original storage may currently hold libc's internal mutex
  // representation. Copy the bytes into pthread_mutex_t storage before
  // inspection to avoid strict aliasing violations.
  LIBC_NAMESPACE::inline_memcpy(&snapshot, mutex_storage, sizeof(snapshot));
  return snapshot;
}

pthread_mutex_t mutex;
static int shared_int = START;

void *counter([[maybe_unused]] void *arg) {
  int last_count = START;
  while (true) {
    LIBC_NAMESPACE::pthread_mutex_lock(&mutex);
    if (shared_int == last_count + 1) {
      shared_int++;
      last_count = shared_int;
    }
    LIBC_NAMESPACE::pthread_mutex_unlock(&mutex);
    if (last_count >= MAX)
      break;
  }
  return nullptr;
}

void relay_counter(const pthread_mutexattr_t *attr = nullptr) {
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&mutex, attr), 0);

  // The idea of this test is that two competing threads will update
  // a counter only if the other thread has updated it.
  pthread_t thread;
  LIBC_NAMESPACE::pthread_create(&thread, nullptr, counter, nullptr);

  int last_count = START;
  while (true) {
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex), 0);
    if (shared_int == START) {
      ++shared_int;
      last_count = shared_int;
    } else if (shared_int != last_count) {
      ASSERT_EQ(shared_int, last_count + 1);
      ++shared_int;
      last_count = shared_int;
    }
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), 0);
    if (last_count > MAX)
      break;
  }

  void *retval = reinterpret_cast<void *>(123);
  LIBC_NAMESPACE::pthread_join(thread, &retval);
  ASSERT_EQ(uintptr_t(retval), uintptr_t(nullptr));

  LIBC_NAMESPACE::pthread_mutex_destroy(&mutex);
}

pthread_mutex_t start_lock, step_lock;
bool started, step;

void *stepper([[maybe_unused]] void *arg) {
  LIBC_NAMESPACE::pthread_mutex_lock(&start_lock);
  started = true;
  LIBC_NAMESPACE::pthread_mutex_unlock(&start_lock);

  LIBC_NAMESPACE::pthread_mutex_lock(&step_lock);
  step = true;
  LIBC_NAMESPACE::pthread_mutex_unlock(&step_lock);
  return nullptr;
}

void wait_and_step() {
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&start_lock, nullptr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&step_lock, nullptr), 0);

  // In this test, we start a new thread but block it before it can make a
  // step. Once we ensure that the thread is blocked, we unblock it.
  // After unblocking, we then verify that the thread was indeed unblocked.
  step = false;
  started = false;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&step_lock), 0);

  pthread_t thread;
  LIBC_NAMESPACE::pthread_create(&thread, nullptr, stepper, nullptr);

  while (true) {
    // Make sure the thread actually started.
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&start_lock), 0);
    bool s = started;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&start_lock), 0);
    if (s)
      break;
  }

  // Since |step_lock| is still locked, |step| should be false.
  ASSERT_FALSE(step);

  // Unlock the step lock and wait until the step is made.
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&step_lock), 0);

  while (true) {
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&step_lock), 0);
    bool current_step_value = step;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&step_lock), 0);
    if (current_step_value)
      break;
  }

  void *retval = reinterpret_cast<void *>(123);
  LIBC_NAMESPACE::pthread_join(thread, &retval);
  ASSERT_EQ(uintptr_t(retval), uintptr_t(nullptr));

  LIBC_NAMESPACE::pthread_mutex_destroy(&start_lock);
  LIBC_NAMESPACE::pthread_mutex_destroy(&step_lock);
}

void trylock_test() {
  pthread_mutex_t trylock_mutex;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&trylock_mutex, nullptr), 0);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&trylock_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&trylock_mutex), EBUSY);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&trylock_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&trylock_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&trylock_mutex), 0);

  LIBC_NAMESPACE::pthread_mutex_destroy(&trylock_mutex);
}

void timedlock_test() {
  pthread_mutex_t timed_mutex;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&timed_mutex, nullptr), 0);

  // Invalid timespec (tv_nsec >= 1'000'000'000)
  struct timespec invalid_ts = {0, 1000000000L};
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_timedlock(&timed_mutex, &invalid_ts),
            EINVAL);

  // Locking an unlocked mutex succeeds
  struct timespec ts = {2000000000L, 0};
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_timedlock(&timed_mutex, &ts), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&timed_mutex), 0);

  // Past timestamp on unlocked mutex should still succeed per POSIX
  struct timespec past_ts = {0, 0};
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_timedlock(&timed_mutex, &past_ts), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&timed_mutex), 0);

  LIBC_NAMESPACE::pthread_mutex_destroy(&timed_mutex);
}

void *trylock_other_thread(void *arg) {
  auto *mutex = reinterpret_cast<pthread_mutex_t *>(arg);
  int result = LIBC_NAMESPACE::pthread_mutex_trylock(mutex);
  if (result == 0)
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(mutex), 0);
  return reinterpret_cast<void *>(uintptr_t(result));
}

void recursive_mutex_test() {
  pthread_mutexattr_t attr;
  pthread_mutex_t recursive_mutex;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_init(&attr), 0);
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE),
      0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&recursive_mutex, &attr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_destroy(&attr), 0);

  pthread_mutex_t snapshot = snapshot_mutex(&recursive_mutex);
  ASSERT_TRUE((snapshot.__kind & 1) != 0);
  ASSERT_EQ(snapshot.__owner, 0);
  ASSERT_EQ(snapshot.__count, 0u);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&recursive_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&recursive_mutex), 0);

  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(
                &thread, nullptr, trylock_other_thread, &recursive_mutex),
            0);
  void *retval = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &retval), 0);
  ASSERT_EQ(uintptr_t(retval), uintptr_t(EBUSY));

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive_mutex), 0);
  snapshot = snapshot_mutex(&recursive_mutex);
  ASSERT_EQ(snapshot.__owner, 0);
  ASSERT_EQ(snapshot.__count, 0u);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&recursive_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&recursive_mutex), 0);
}

[[maybe_unused]]
static pthread_mutex_t test_initializer = PTHREAD_MUTEX_INITIALIZER;

// POSIX.1 requires PTHREAD_MUTEX_INITIALIZER is consistent with
// pthread_mutex_init(m, nullptr).
void initializer_acts_the_same_as_null_attr() {
  pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
  pthread_mutex_t mutex_from_init;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&mutex_from_init, nullptr), 0);

  pthread_mutex_t mutex_snapshot = snapshot_mutex(&mutex);
  pthread_mutex_t mutex_from_init_snapshot = snapshot_mutex(&mutex_from_init);
  // Do per-field comparison. We cannot do direct bytewise comparison because
  // the layout has padding bits and __builtin_clear_padding is not available.
  ASSERT_EQ(mutex_snapshot.__ftxw.__word,
            mutex_from_init_snapshot.__ftxw.__word);
  ASSERT_EQ(mutex_snapshot.__kind & 0x20,
            mutex_from_init_snapshot.__kind & 0x20);
  ASSERT_EQ(mutex_snapshot.__kind & 1, mutex_from_init_snapshot.__kind & 1);
  ASSERT_EQ(mutex_snapshot.__kind & 0x10,
            mutex_from_init_snapshot.__kind & 0x10);
  ASSERT_EQ(mutex_snapshot.__kind & 0x80,
            mutex_from_init_snapshot.__kind & 0x80);
  ASSERT_EQ(mutex_snapshot.__kind & 2, mutex_from_init_snapshot.__kind & 2);
  ASSERT_EQ(mutex_snapshot.__owner, mutex_from_init_snapshot.__owner);
  ASSERT_EQ(mutex_snapshot.__count, mutex_from_init_snapshot.__count);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&mutex), EBUSY);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&mutex), EBUSY);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&mutex), 0);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex_from_init), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&mutex_from_init), EBUSY);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex_from_init), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&mutex_from_init), 0);
}

// The GNU initializers for the other kinds take effect without a call to
// pthread_mutex_init.
void static_kind_initializers() {
  pthread_mutex_t recursive = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive), EPERM);

  pthread_mutex_t checking = PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&checking), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&checking), EDEADLK);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&checking), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&checking), EPERM);
}

#ifdef __ANDROID__
// The initialisers in Android binaries have the type in the first word.
void android_static_initializers() {
  pthread_mutex_t recursive = PTHREAD_MUTEX_INITIALIZER;
  *reinterpret_cast<unsigned *>(&recursive) = 0x4000;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&recursive), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&recursive), 0);

  pthread_mutex_t checking = PTHREAD_MUTEX_INITIALIZER;
  *reinterpret_cast<unsigned *>(&checking) = 0x8000;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&checking), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&checking), EDEADLK);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&checking), 0);
}
#endif

void error_checking_mutex_test() {
  pthread_mutexattr_t attr;
  pthread_mutex_t error_checking_mutex;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_init(&attr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_settype(&attr,
                                                      PTHREAD_MUTEX_ERRORCHECK),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&error_checking_mutex, &attr),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_destroy(&attr), 0);

  pthread_mutex_t snapshot = snapshot_mutex(&error_checking_mutex);
  ASSERT_TRUE((snapshot.__kind & 2) != 0);
  ASSERT_EQ(snapshot.__owner, 0);
  ASSERT_EQ(snapshot.__count, 0u);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&error_checking_mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&error_checking_mutex),
            EDEADLK);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&error_checking_mutex), EDEADLK);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&error_checking_mutex), 0);

  snapshot = snapshot_mutex(&error_checking_mutex);
  ASSERT_EQ(snapshot.__owner, 0);
  ASSERT_EQ(snapshot.__count, 0u);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&error_checking_mutex), 0);
}

static constexpr int THREAD_COUNT = 10;
static pthread_mutex_t multiple_waiter_lock;
static pthread_mutex_t counter_lock;
static int wait_count = 0;

void *waiter_func(void *) {
  LIBC_NAMESPACE::pthread_mutex_lock(&counter_lock);
  ++wait_count;
  LIBC_NAMESPACE::pthread_mutex_unlock(&counter_lock);

  // Block on the waiter lock until the main
  // thread unblocks.
  LIBC_NAMESPACE::pthread_mutex_lock(&multiple_waiter_lock);
  LIBC_NAMESPACE::pthread_mutex_unlock(&multiple_waiter_lock);

  LIBC_NAMESPACE::pthread_mutex_lock(&counter_lock);
  --wait_count;
  LIBC_NAMESPACE::pthread_mutex_unlock(&counter_lock);

  return nullptr;
}

void multiple_waiters() {
  LIBC_NAMESPACE::pthread_mutex_init(&multiple_waiter_lock, nullptr);
  LIBC_NAMESPACE::pthread_mutex_init(&counter_lock, nullptr);

  LIBC_NAMESPACE::pthread_mutex_lock(&multiple_waiter_lock);
  pthread_t waiters[THREAD_COUNT];
  for (int i = 0; i < THREAD_COUNT; ++i) {
    LIBC_NAMESPACE::pthread_create(waiters + i, nullptr, waiter_func, nullptr);
  }

  // Spin until the counter is incremented to the desired
  // value.
  while (true) {
    LIBC_NAMESPACE::pthread_mutex_lock(&counter_lock);
    if (wait_count == THREAD_COUNT) {
      LIBC_NAMESPACE::pthread_mutex_unlock(&counter_lock);
      break;
    }
    LIBC_NAMESPACE::pthread_mutex_unlock(&counter_lock);
  }

  LIBC_NAMESPACE::pthread_mutex_unlock(&multiple_waiter_lock);

  void *retval;
  for (int i = 0; i < THREAD_COUNT; ++i) {
    LIBC_NAMESPACE::pthread_join(waiters[i], &retval);
  }

  ASSERT_EQ(wait_count, 0);

  LIBC_NAMESPACE::pthread_mutex_destroy(&multiple_waiter_lock);
  LIBC_NAMESPACE::pthread_mutex_destroy(&counter_lock);
}

void *timedlock_other_thread(void *arg) {
  auto *mutex = reinterpret_cast<pthread_mutex_t *>(arg);
  timespec deadline;
  LIBC_NAMESPACE::clock_gettime(CLOCK_REALTIME, &deadline);
  deadline.tv_nsec += 10'000'000;
  if (deadline.tv_nsec >= 1'000'000'000) {
    deadline.tv_nsec -= 1'000'000'000;
    ++deadline.tv_sec;
  }
  int result = LIBC_NAMESPACE::pthread_mutex_timedlock(mutex, &deadline);
  if (result == 0)
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(mutex), 0);
  return reinterpret_cast<void *>(uintptr_t(result));
}

void *lock_and_exit(void *arg) {
  auto *m = reinterpret_cast<pthread_mutex_t *>(arg);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(m), 0);
  return nullptr;
}

void priority_inherit_test() {
  pthread_mutexattr_t attr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_init(&attr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_setprotocol(&attr,
                                                          PTHREAD_PRIO_INHERIT),
            0);

  // Two threads handing a counter back and forth contend for the lock all
  // the time, so the kernel takes and gives it on their behalf.
  shared_int = START;
  relay_counter(&attr);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&mutex, &attr), 0);
  ASSERT_TRUE((snapshot_mutex(&mutex).__kind & 0x20) != 0);
  // The word holds the owner, which is what the kernel boosts.
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex), 0);
  ASSERT_NE(snapshot_mutex(&mutex).__ftxw.__word, 0u);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), 0);
  ASSERT_EQ(snapshot_mutex(&mutex).__ftxw.__word, 0u);

  pthread_t thread;
  void *retval = nullptr;
  // Held here, another thread neither takes it nor waits past its deadline.
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           trylock_other_thread, &mutex),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &retval), 0);
  ASSERT_EQ(uintptr_t(retval), uintptr_t(EBUSY));
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           timedlock_other_thread, &mutex),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &retval), 0);
  ASSERT_EQ(uintptr_t(retval), uintptr_t(ETIMEDOUT));
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&mutex), 0);

  // An owner that exits without unlocking leaves the mutex locked.
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&mutex, &attr), 0);
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_create(&thread, nullptr, lock_and_exit, &mutex),
      0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, nullptr), 0);
  ASSERT_EQ(uintptr_t(timedlock_other_thread(&mutex)), uintptr_t(ETIMEDOUT));

  // Recursion is counted as for any other mutex.
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE),
      0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_init(&mutex, &attr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_lock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           trylock_other_thread, &mutex),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &retval), 0);
  ASSERT_EQ(uintptr_t(retval), uintptr_t(EBUSY));
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&mutex), EPERM);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_destroy(&mutex), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_mutexattr_destroy(&attr), 0);
}

TEST_MAIN() {
  relay_counter();
  wait_and_step();
  trylock_test();
  recursive_mutex_test();
  initializer_acts_the_same_as_null_attr();
  static_kind_initializers();
#ifdef __ANDROID__
  android_static_initializers();
#endif
  error_checking_mutex_test();
  multiple_waiters();
  timedlock_test();
  priority_inherit_test();
  return 0;
}
