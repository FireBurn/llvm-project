//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for thread cancellation
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/time_macros.h"
#include "hdr/types/sem_t.h"
#include "hdr/types/struct_timespec.h"
#include "src/__support/CPP/atomic.h"
#include "src/pthread/__pthread_cleanup_pop.h"
#include "src/pthread/__pthread_cleanup_push.h"
#include "src/pthread/pthread_attr_destroy.h"
#include "src/pthread/pthread_attr_init.h"
#include "src/pthread/pthread_attr_setstack.h"
#include "src/pthread/pthread_cancel.h"
#include "src/pthread/pthread_cond_clockwait.h"
#include "src/pthread/pthread_cond_destroy.h"
#include "src/pthread/pthread_cond_init.h"
#include "src/pthread/pthread_cond_signal.h"
#include "src/pthread/pthread_cond_wait.h"
#include "src/pthread/pthread_condattr_destroy.h"
#include "src/pthread/pthread_condattr_init.h"
#include "src/pthread/pthread_condattr_setpshared.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/pthread/pthread_mutex_lock.h"
#include "src/pthread/pthread_mutex_trylock.h"
#include "src/pthread/pthread_mutex_unlock.h"
#include "src/pthread/pthread_setcancelstate.h"
#include "src/pthread/pthread_setcanceltype.h"
#include "src/pthread/pthread_testcancel.h"
#include "src/semaphore/sem_destroy.h"
#include "src/semaphore/sem_init.h"
#include "src/semaphore/sem_timedwait.h"
#include "src/semaphore/sem_wait.h"
#include "src/sys/epoll/epoll_create1.h"
#include "src/sys/epoll/epoll_wait.h"
#include "src/time/clock_nanosleep.h"
#include "src/unistd/close.h"
#include "src/unistd/pipe.h"
#include "src/unistd/read.h"
#include "src/unistd/usleep.h"
#include "src/unistd/write.h"
#include "test/UnitTest/Test.h"

#include <pthread.h>

// The public macros call the functions by their plain names, which the test
// build does not have; these do the same through the namespaced ones.
#define TEST_CLEANUP_PUSH(routine, arg)                                        \
  {                                                                            \
    struct __pthread_cleanup_frame __frame;                                    \
    LIBC_NAMESPACE::__pthread_cleanup_push(&__frame, (routine), (arg));

#ifdef __ANDROID__ // bionic's is given the frame too
#define TEST_CLEANUP_POP(execute)                                              \
  LIBC_NAMESPACE::__pthread_cleanup_pop(&__frame, (execute));                  \
  }
#else
#define TEST_CLEANUP_POP(execute)                                              \
  LIBC_NAMESPACE::__pthread_cleanup_pop((execute));                            \
  }
#endif

// A thread cannot be handed a context, so what each one reports is here.
static LIBC_NAMESPACE::cpp::Atomic<int> cleanup_ran;
static LIBC_NAMESPACE::cpp::Atomic<int> reached_loop;
static LIBC_NAMESPACE::cpp::Atomic<int> past_the_end;
static LIBC_NAMESPACE::cpp::Atomic<int> inner_ran;
static LIBC_NAMESPACE::cpp::Atomic<int> outer_ran;
static LIBC_NAMESPACE::cpp::Atomic<int> order;
static int pipe_fds[2];

static void reset() {
  cleanup_ran.store(0);
  reached_loop.store(0);
  past_the_end.store(0);
  inner_ran.store(0);
  outer_ran.store(0);
  order.store(0);
}

static void note_cleanup(void *) { cleanup_ran.store(1); }
static void note_inner(void *) { inner_ran.store(order.fetch_add(1) + 1); }
static void note_outer(void *) { outer_ran.store(order.fetch_add(1) + 1); }

// Waits on a pipe nothing writes to, which is where the request finds it.
static void *blocked_in_read(void *) {
  TEST_CLEANUP_PUSH(note_cleanup, nullptr);
  char c;
  LIBC_NAMESPACE::read(pipe_fds[0], &c, 1);
  past_the_end.store(1);
  TEST_CLEANUP_POP(0);
  return reinterpret_cast<void *>(1);
}

// Never blocks, so only the point it asks for gives it a chance to stop.
static void *asks_to_be_cancelled(void *) {
  for (;;) {
    reached_loop.store(1);
    LIBC_NAMESPACE::pthread_testcancel();
  }
  return reinterpret_cast<void *>(1);
}

// Turns cancellation off, so the request has to wait for it to come back on
// and for a cancellation point after that.
static LIBC_NAMESPACE::cpp::Atomic<int> request_sent;

static void *refuses_for_a_while(void *) {
  int previous = -1;
  LIBC_NAMESPACE::pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous);
  reached_loop.store(previous == PTHREAD_CANCEL_ENABLE ? 1 : 2);
  // Every one of these is a cancellation point that has to be got past,
  // because cancellation is off.
  while (request_sent.load() == 0)
    LIBC_NAMESPACE::pthread_testcancel();
  LIBC_NAMESPACE::pthread_testcancel();
  LIBC_NAMESPACE::pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, nullptr);
  // And this one is where it stops.
  LIBC_NAMESPACE::pthread_testcancel();
  past_the_end.store(1);
  return reinterpret_cast<void *>(1);
}

static void *nested_handlers(void *) {
  TEST_CLEANUP_PUSH(note_outer, nullptr);
  TEST_CLEANUP_PUSH(note_inner, nullptr);
  char c;
  LIBC_NAMESPACE::read(pipe_fds[0], &c, 1);
  TEST_CLEANUP_POP(0);
  TEST_CLEANUP_POP(0);
  return reinterpret_cast<void *>(1);
}

static void *pops_its_own_handler(void *) {
  TEST_CLEANUP_PUSH(note_cleanup, nullptr);
  TEST_CLEANUP_POP(1);
  return reinterpret_cast<void *>(7);
}

static void *blocked_in_join(void *target) {
  reached_loop.store(1);
  LIBC_NAMESPACE::pthread_join(*static_cast<pthread_t *>(target), nullptr);
  past_the_end.store(1);
  return reinterpret_cast<void *>(1);
}

// Far enough ahead that only a request ends the wait.
static constexpr struct timespec FAR_AWAY = {0x7fffffff, 0};

static pthread_mutex_t condition_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition;
static sem_t semaphore;

static void unlock_the_mutex(void *) {
  LIBC_NAMESPACE::pthread_mutex_unlock(&condition_mutex);
}

static void *blocked_in_cond_wait(void *) {
  LIBC_NAMESPACE::pthread_mutex_lock(&condition_mutex);
  TEST_CLEANUP_PUSH(unlock_the_mutex, nullptr);
  for (;;)
    LIBC_NAMESPACE::pthread_cond_wait(&condition, &condition_mutex);
  TEST_CLEANUP_POP(0);
}

static void *blocked_in_cond_clockwait(void *) {
  LIBC_NAMESPACE::pthread_mutex_lock(&condition_mutex);
  TEST_CLEANUP_PUSH(unlock_the_mutex, nullptr);
  while (LIBC_NAMESPACE::pthread_cond_clockwait(
             &condition, &condition_mutex, CLOCK_MONOTONIC, &FAR_AWAY) == 0)
    ;
  past_the_end.store(1);
  TEST_CLEANUP_POP(1);
  return nullptr;
}

static void *blocked_in_sem_wait(void *) {
  LIBC_NAMESPACE::sem_wait(&semaphore);
  return nullptr;
}

static void *blocked_in_sem_timedwait(void *) {
  LIBC_NAMESPACE::sem_timedwait(&semaphore, &FAR_AWAY);
  return nullptr;
}

static void *blocked_in_clock_nanosleep(void *) {
  reached_loop.store(1);
  LIBC_NAMESPACE::clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &FAR_AWAY,
                                  nullptr);
  return nullptr;
}

static void *blocked_in_usleep(void *) {
  reached_loop.store(1);
  LIBC_NAMESPACE::usleep(0x7fffffff);
  return nullptr;
}

static void *blocked_in_epoll_wait(void *) {
  int epoll_fd = LIBC_NAMESPACE::epoll_create1(0);
  struct epoll_event event;
  reached_loop.store(1);
  LIBC_NAMESPACE::epoll_wait(epoll_fd, &event, 1, -1);
  return nullptr;
}

// Cancels the thread once it has had a chance to get where it is going.
static void *cancel_after_it_starts(pthread_t thread,
                                    LIBC_NAMESPACE::cpp::Atomic<int> &started) {
  while (started.load() == 0)
    ;
  LIBC_NAMESPACE::pthread_cancel(thread);
  void *result = nullptr;
  LIBC_NAMESPACE::pthread_join(thread, &result);
  return result;
}

TEST(LlvmLibcPthreadCancelTest, CancelsAThreadBlockedInARead) {
  reset();
  ASSERT_EQ(LIBC_NAMESPACE::pipe(pipe_fds), 0);
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, blocked_in_read,
                                           nullptr),
            0);
  // Nothing is written, so the thread is in the read until it is cancelled.
  LIBC_NAMESPACE::pthread_cancel(thread);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  EXPECT_EQ(result, PTHREAD_CANCELED);
  EXPECT_EQ(cleanup_ran.load(), 1);
  EXPECT_EQ(past_the_end.load(), 0);
  LIBC_NAMESPACE::close(pipe_fds[0]);
  LIBC_NAMESPACE::close(pipe_fds[1]);
}

TEST(LlvmLibcPthreadCancelTest, TestCancelIsACancellationPoint) {
  reset();
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           asks_to_be_cancelled, nullptr),
            0);
  void *result = cancel_after_it_starts(thread, reached_loop);
  EXPECT_EQ(result, PTHREAD_CANCELED);
}

TEST(LlvmLibcPthreadCancelTest, ARequestWaitsWhileCancellationIsOff) {
  reset();
  request_sent.store(0);
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           refuses_for_a_while, nullptr),
            0);
  while (reached_loop.load() == 0)
    ;
  LIBC_NAMESPACE::pthread_cancel(thread);
  request_sent.store(1);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  // It got past every point while cancellation was off, and stopped at the
  // first one after it was turned back on.
  EXPECT_EQ(reached_loop.load(), 1);
  EXPECT_EQ(past_the_end.load(), 0);
  EXPECT_EQ(result, PTHREAD_CANCELED);
}

TEST(LlvmLibcPthreadCancelTest, HandlersRunInnermostFirst) {
  reset();
  ASSERT_EQ(LIBC_NAMESPACE::pipe(pipe_fds), 0);
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, nested_handlers,
                                           nullptr),
            0);
  LIBC_NAMESPACE::pthread_cancel(thread);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  EXPECT_EQ(result, PTHREAD_CANCELED);
  EXPECT_EQ(inner_ran.load(), 1);
  EXPECT_EQ(outer_ran.load(), 2);
  LIBC_NAMESPACE::close(pipe_fds[0]);
  LIBC_NAMESPACE::close(pipe_fds[1]);
}

TEST(LlvmLibcPthreadCancelTest, PopRunsTheHandlerWithoutCancelling) {
  reset();
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           pops_its_own_handler, nullptr),
            0);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  EXPECT_EQ(cleanup_ran.load(), 1);
  EXPECT_EQ(result, reinterpret_cast<void *>(7));
}

TEST(LlvmLibcPthreadCancelTest, RejectsUnknownStateAndType) {
  EXPECT_EQ(LIBC_NAMESPACE::pthread_setcancelstate(42, nullptr), EINVAL);
  EXPECT_EQ(LIBC_NAMESPACE::pthread_setcanceltype(42, nullptr), EINVAL);
}

TEST(LlvmLibcPthreadCancelTest, StateAndTypeReportWhatTheyReplaced) {
  int previous = -1;
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous),
      0);
  EXPECT_EQ(previous, PTHREAD_CANCEL_ENABLE);
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, &previous),
      0);
  EXPECT_EQ(previous, PTHREAD_CANCEL_DISABLE);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS,
                                                  &previous),
            0);
  EXPECT_EQ(previous, PTHREAD_CANCEL_DEFERRED);
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, &previous),
      0);
  EXPECT_EQ(previous, PTHREAD_CANCEL_ASYNCHRONOUS);
}

TEST(LlvmLibcPthreadCancelTest, CancelsAThreadBlockedInAJoin) {
  reset();
  ASSERT_EQ(LIBC_NAMESPACE::pipe(pipe_fds), 0);
  pthread_t target;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&target, nullptr, blocked_in_read,
                                           nullptr),
            0);
  pthread_t joiner;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&joiner, nullptr, blocked_in_join,
                                           &target),
            0);
  EXPECT_EQ(cancel_after_it_starts(joiner, reached_loop), PTHREAD_CANCELED);
  // The joiner gave up its claim, so the thread can still be joined.
  EXPECT_EQ(cleanup_ran.load(), 0);
  EXPECT_EQ(LIBC_NAMESPACE::pthread_cancel(target), 0);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(target, &result), 0);
  EXPECT_EQ(result, PTHREAD_CANCELED);
  LIBC_NAMESPACE::close(pipe_fds[0]);
  LIBC_NAMESPACE::close(pipe_fds[1]);
}

TEST(LlvmLibcPthreadCancelTest, AFinishedThreadCanBeCancelled) {
  reset();
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           pops_its_own_handler, nullptr),
            0);
  while (cleanup_ran.load() == 0)
    ;
  // Every one of these is good, whether or not the thread has gone yet.
  for (int i = 0; i < 1000; ++i)
    ASSERT_EQ(LIBC_NAMESPACE::pthread_cancel(thread), 0);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  EXPECT_EQ(result, reinterpret_cast<void *>(7));
}

// The mutex has to be held again when the handlers run, and the condition
// variable has to be left without the thread that stopped.
static void test_cancelled_wait(int pshared, void *(*wait)(void *)) {
  pthread_condattr_t attr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_condattr_init(&attr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_condattr_setpshared(&attr, pshared), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_cond_init(&condition, &attr), 0);
  for (int i = 0; i < 500; ++i) {
    reset();
    pthread_t thread;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, wait, nullptr),
              0);
    for (volatile int spin = 0; spin < i * 80; spin = spin + 1)
      ;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_cancel(thread), 0);
    void *result = nullptr;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
    ASSERT_EQ(result, PTHREAD_CANCELED);
    ASSERT_EQ(past_the_end.load(), 0);
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_trylock(&condition_mutex), 0);
    ASSERT_EQ(LIBC_NAMESPACE::pthread_mutex_unlock(&condition_mutex), 0);
    ASSERT_EQ(LIBC_NAMESPACE::pthread_cond_signal(&condition), 0);
  }
  EXPECT_EQ(LIBC_NAMESPACE::pthread_cond_destroy(&condition), 0);
  EXPECT_EQ(LIBC_NAMESPACE::pthread_condattr_destroy(&attr), 0);
}

TEST(LlvmLibcPthreadCancelTest, CancelsAConditionVariableWait) {
  test_cancelled_wait(PTHREAD_PROCESS_PRIVATE, blocked_in_cond_wait);
  test_cancelled_wait(PTHREAD_PROCESS_SHARED, blocked_in_cond_wait);
  test_cancelled_wait(PTHREAD_PROCESS_PRIVATE, blocked_in_cond_clockwait);
  test_cancelled_wait(PTHREAD_PROCESS_SHARED, blocked_in_cond_clockwait);
}

TEST(LlvmLibcPthreadCancelTest, CancelsASemaphoreWait) {
  ASSERT_EQ(LIBC_NAMESPACE::sem_init(&semaphore, 0, 0), 0);
  void *(*const waits[])(void *) = {blocked_in_sem_wait,
                                    blocked_in_sem_timedwait};
  for (auto wait : waits) {
    for (int i = 0; i < 500; ++i) {
      reset();
      pthread_t thread;
      ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, wait, nullptr),
                0);
      for (volatile int spin = 0; spin < i * 80; spin = spin + 1)
        ;
      ASSERT_EQ(LIBC_NAMESPACE::pthread_cancel(thread), 0);
      void *result = nullptr;
      ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
      ASSERT_EQ(result, PTHREAD_CANCELED);
    }
  }
  EXPECT_EQ(LIBC_NAMESPACE::sem_destroy(&semaphore), 0);
}

TEST(LlvmLibcPthreadCancelTest, CancelsAClockNanosleep) {
  reset();
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr,
                                           blocked_in_clock_nanosleep, nullptr),
            0);
  EXPECT_EQ(cancel_after_it_starts(thread, reached_loop), PTHREAD_CANCELED);
}

TEST(LlvmLibcPthreadCancelTest, CancelsCallsPosixDoesNotList) {
  void *(*const calls[])(void *) = {blocked_in_usleep, blocked_in_epoll_wait};
  for (auto call : calls) {
    reset();
    pthread_t thread;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, call, nullptr),
              0);
    EXPECT_EQ(cancel_after_it_starts(thread, reached_loop), PTHREAD_CANCELED);
  }
}

// The request comes at every point from before the thread starts to when it is
// blocked. One that is missed leaves the join waiting for good.
TEST(LlvmLibcPthreadCancelTest, ARequestIsNotMissedOnTheWayIntoACall) {
  ASSERT_EQ(LIBC_NAMESPACE::pipe(pipe_fds), 0);
  for (int i = 0; i < 2000; ++i) {
    reset();
    pthread_t thread;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, blocked_in_read,
                                             nullptr),
              0);
    for (volatile int spin = 0; spin < i * 20; spin = spin + 1)
      ;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_cancel(thread), 0);
    void *result = nullptr;
    ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
    ASSERT_EQ(result, PTHREAD_CANCELED);
  }
  LIBC_NAMESPACE::close(pipe_fds[0]);
  LIBC_NAMESPACE::close(pipe_fds[1]);
}

// A stack from the caller may hold anything. None of it is a request.
TEST(LlvmLibcPthreadCancelTest, ADirtyStackIsNoRequest) {
  constexpr size_t SIZE = 256 * 1024;
  alignas(4096) static char stack[SIZE];
  for (char &c : stack)
    c = 0x55;
  pthread_attr_t attr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_attr_init(&attr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_attr_setstack(&attr, stack, SIZE), 0);
  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, &attr, pops_its_own_handler,
                                           nullptr),
            0);
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  EXPECT_EQ(result, reinterpret_cast<void *>(7));
  LIBC_NAMESPACE::pthread_attr_destroy(&attr);
}
