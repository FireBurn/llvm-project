//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Opens a library that reaches its thread locals at fixed offsets from the
/// thread pointer, and uses them in threads made before and after.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>

using Call = int (*)();

static constexpr int THREADS = 8;
static Call bump;
static Call get_zero;
static sem_t opened;
static __thread int own = 11;

static void *use(void *) {
  CHECK(own == 11);
  CHECK(bump() == 43);
  CHECK(get_zero() == 0);
  CHECK(own == 11);
  return nullptr;
}

static void *wait_and_use(void *) {
  sem_wait(&opened);
  return use(nullptr);
}

extern "C" int main() {
  pthread_t before[THREADS];
  CHECK(sem_init(&opened, 0, 0) == 0);
  for (pthread_t &thread : before)
    CHECK(pthread_create(&thread, nullptr, wait_and_use, nullptr) == 0);

  void *handle = dlopen(LIBC_TEST_DL_STATIC_TLS, RTLD_NOW);
  CHECK(handle != nullptr);
  if (!handle)
    return 1;
  bump = reinterpret_cast<Call>(dlsym(handle, "llvm_libc_static_tls_bump"));
  get_zero =
      reinterpret_cast<Call>(dlsym(handle, "llvm_libc_static_tls_get_zero"));
  CHECK(bump && get_zero);
  if (failures)
    return 1;

  use(nullptr);
  for (int i = 0; i < THREADS; ++i)
    sem_post(&opened);
  for (pthread_t &thread : before)
    CHECK(pthread_join(thread, nullptr) == 0);
  pthread_t after;
  CHECK(pthread_create(&after, nullptr, use, nullptr) == 0);
  CHECK(pthread_join(after, nullptr) == 0);

  // Another library finds the same one, though it asks __tls_get_addr.
  void *user = dlopen(LIBC_TEST_DL_STATIC_TLS_USER, RTLD_NOW);
  CHECK(user != nullptr);
  if (user) {
    Call read =
        reinterpret_cast<Call>(dlsym(user, "llvm_libc_static_tls_read"));
    CHECK(read != nullptr && read() == 43);
  }

  CHECK(dlopen(LIBC_TEST_DL_STATIC_TLS_HUGE, RTLD_NOW) == nullptr);
  const char *error = dlerror();
  CHECK(error != nullptr && strstr(error, "static TLS") != nullptr);

  // Its place is not given to another, so it stays.
  CHECK(dlclose(handle) == 0);
  CHECK(bump() == 44);
  return failures == 0 ? 0 : 1;
}
