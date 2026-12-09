//===-- Test that bionic's TLS slots are left alone -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Android binaries use the words at fixed offsets from the thread pointer.
/// Writing them must not disturb any library's thread locals, and the stack
/// guard slot must hold a value, in the first thread and in later ones.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <errno.h>
#include <pthread.h>
#include <stdint.h>

static void check_slots() {
  auto *slot = static_cast<uintptr_t *>(__builtin_thread_pointer());
  // errno lives in libc.so, the first object here with thread locals.
  CHECK(reinterpret_cast<uintptr_t>(&errno) >=
        reinterpret_cast<uintptr_t>(slot + 8));
  CHECK(slot[5] != 0);
  const uintptr_t guard = slot[5];
  errno = 1234;
  // The slots code outside libc writes.
  slot[2] = slot[3] = slot[4] = slot[7] = ~uintptr_t(0);
  CHECK(errno == 1234);
  CHECK(slot[5] == guard);
}

static void *thread_body(void *) {
  check_slots();
  return nullptr;
}

extern "C" int main() {
  check_slots();
  pthread_t thread;
  CHECK(pthread_create(&thread, nullptr, thread_body, nullptr) == 0);
  CHECK(pthread_join(thread, nullptr) == 0);
  return failures != 0;
}
