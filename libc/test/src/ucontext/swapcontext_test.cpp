//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for makecontext and swapcontext
///
//===----------------------------------------------------------------------===//

#include "src/ucontext/getcontext.h"
#include "src/ucontext/makecontext.h"
#include "src/ucontext/swapcontext.h"
#include "test/UnitTest/Test.h"

#include <ucontext.h>

// The stack the made context runs on. It belongs to that context alone for
// as long as it is running, so it is not shared between the tests.
alignas(16) static char stack[65536];

static ucontext_t made;
static ucontext_t caller;

static volatile int reached = 0;
static volatile int first_argument = 0;
static volatile int second_argument = 0;

static void entry() { reached = 1; }

static void entry_with_arguments(int first, int second) {
  first_argument = first;
  second_argument = second;
  reached = 2;
}

// swapcontext saves where it was called and goes to the other context, which
// comes back the same way when the function it was made with returns.
TEST(LlvmLibcSwapcontextTest, GoesToAMadeContextAndComesBack) {
  reached = 0;
  ASSERT_EQ(LIBC_NAMESPACE::getcontext(&made), 0);
  made.uc_stack.ss_sp = stack;
  made.uc_stack.ss_size = sizeof(stack);
  made.uc_link = &caller;
  LIBC_NAMESPACE::makecontext(&made, &entry, 0);

  ASSERT_EQ(LIBC_NAMESPACE::swapcontext(&caller, &made), 0);
  ASSERT_EQ(reached, 1);
}

// The arguments given to makecontext reach the function it was made with.
TEST(LlvmLibcSwapcontextTest, PassesTheArgumentsItWasGiven) {
  reached = 0;
  first_argument = 0;
  second_argument = 0;

  ASSERT_EQ(LIBC_NAMESPACE::getcontext(&made), 0);
  made.uc_stack.ss_sp = stack;
  made.uc_stack.ss_size = sizeof(stack);
  made.uc_link = &caller;
  LIBC_NAMESPACE::makecontext(
      &made, reinterpret_cast<void (*)()>(&entry_with_arguments), 2, 11, 22);

  ASSERT_EQ(LIBC_NAMESPACE::swapcontext(&caller, &made), 0);
  ASSERT_EQ(reached, 2);
  ASSERT_EQ(first_argument, 11);
  ASSERT_EQ(second_argument, 22);
}

static long arguments[10];

static void entry_with_many_arguments(long a, long b, long c, long d, long e,
                                      long f, long g, long h, long i, long j) {
  const long given[] = {a, b, c, d, e, f, g, h, i, j};
  for (int n = 0; n < 10; ++n)
    arguments[n] = given[n];
}

// No architecture has registers for all of these.
TEST(LlvmLibcSwapcontextTest, PassesArgumentsOnTheStack) {
  ASSERT_EQ(LIBC_NAMESPACE::getcontext(&made), 0);
  made.uc_stack.ss_sp = stack;
  made.uc_stack.ss_size = sizeof(stack);
  made.uc_link = &caller;
  LIBC_NAMESPACE::makecontext(
      &made, reinterpret_cast<void (*)()>(&entry_with_many_arguments), 10, 1L,
      2L, 3L, 4L, 5L, 6L, 7L, 8L, 9L, 10L);

  ASSERT_EQ(LIBC_NAMESPACE::swapcontext(&caller, &made), 0);
  for (long n = 0; n < 10; ++n)
    EXPECT_EQ(arguments[n], n + 1);
}

static double kept_across_the_switch(double value) {
  double product = value * 3.0;
  LIBC_NAMESPACE::swapcontext(&caller, &made);
  return product + value;
}

static volatile double overwritten;

static void entry_using_floating_point() {
  double a = 1.5, b = 2.5, c = 3.5, d = 4.5, e = 5.5, f = 6.5, g = 7.5, h = 8.5;
  for (int n = 0; n < 4; ++n) {
    a += b;
    b += c;
    c += d;
    d += e;
    e += f;
    f += g;
    g += h;
    h += a;
  }
  overwritten = a + b + c + d + e + f + g + h;
}

TEST(LlvmLibcSwapcontextTest, KeepsFloatingPointValues) {
  ASSERT_EQ(LIBC_NAMESPACE::getcontext(&made), 0);
  made.uc_stack.ss_sp = stack;
  made.uc_stack.ss_size = sizeof(stack);
  made.uc_link = &caller;
  LIBC_NAMESPACE::makecontext(&made, &entry_using_floating_point, 0);
  EXPECT_TRUE(kept_across_the_switch(2.0) == 8.0);
}
