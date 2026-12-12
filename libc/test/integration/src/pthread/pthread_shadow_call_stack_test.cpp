//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Test that each thread has a shadow call stack of its own.
///
//===----------------------------------------------------------------------===//

#include "hdr/stdint_proxy.h"
#include "src/__support/CPP/atomic.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/sched/sched_yield.h"
#include "test/IntegrationTest/test.h"

static uintptr_t x18() {
  uintptr_t value;
  __asm__ volatile("mov %0, x18" : "=r"(value));
  return value;
}

static uintptr_t main_stack;

static LIBC_NAMESPACE::cpp::Atomic<int> running = 0;

static void *worker(void *) {
  const uintptr_t mine = x18();
  // Both threads are alive at once, so neither has the other's stack.
  running.fetch_add(1);
  while (running.load() != 2)
    LIBC_NAMESPACE::sched_yield();
  ASSERT_TRUE(mine != 0);
  // Not the creator's, which the new thread starts out holding.
  ASSERT_TRUE(mine != main_stack);
  return reinterpret_cast<void *>(mine);
}

TEST_MAIN() {
  // The integration test startup does not give the main thread a shadow call
  // stack (the Android and dynamic startup code do), so this may be zero.
  main_stack = x18();

  pthread_t first, second;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&first, nullptr, worker, nullptr),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&second, nullptr, worker, nullptr),
            0);
  void *one = nullptr, *two = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(first, &one), 0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(second, &two), 0);
  ASSERT_TRUE(one != nullptr && two != nullptr && one != two);
  return 0;
}
