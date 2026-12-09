//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A static program's thread locals stay clear of bionic's reserved words.
///
//===----------------------------------------------------------------------===//

#include "hdr/stdint_proxy.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "test/IntegrationTest/test.h"

#include <pthread.h>

static thread_local int initialised = 42;
static thread_local unsigned char zeroed[64];

static void check_thread_locals() {
  uintptr_t tp;
  asm("mrs %0, tpidr_el0" : "=r"(tp));
  ASSERT_TRUE(reinterpret_cast<uintptr_t>(&initialised) - tp >= 64);
  ASSERT_TRUE(reinterpret_cast<uintptr_t>(zeroed) - tp >= 64);

  const uintptr_t guard = *reinterpret_cast<uintptr_t *>(tp + 0x28);
  ASSERT_TRUE(guard != 0);
  ASSERT_EQ(initialised, 42);
  initialised = 7;
  for (unsigned char &byte : zeroed)
    byte = 0xff;
  ASSERT_EQ(*reinterpret_cast<volatile uintptr_t *>(tp + 0x28), guard);
}

static void *run_in_thread(void *) {
  check_thread_locals();
  return nullptr;
}

TEST_MAIN() {
  check_thread_locals();
  pthread_t thread;
  ASSERT_EQ(
      LIBC_NAMESPACE::pthread_create(&thread, nullptr, run_in_thread, nullptr),
      0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, nullptr), 0);
  return 0;
}
