//===-- Test that dlclose drops fork handlers -----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A handler registered by an object runs at fork while the object is loaded,
/// and must not be called after dlclose unmaps it.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>
#include <pthread.h>
#include <sys/wait.h>
#include <unistd.h>

static int calls = 0;
static int own = 0;

extern "C" void llvm_libc_dl_atfork_count() { ++calls; }
static void count_own() { ++own; }

static bool fork_once() {
  pid_t child = fork();
  if (child == 0)
    _exit(0);
  int status = 0;
  return child > 0 && waitpid(child, &status, 0) == child &&
         WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

extern "C" int main() {
  void *handle = dlopen(LIBC_TEST_DL_ATFORK_OBJECT, RTLD_NOW);
  CHECK(handle != nullptr);
  if (!handle)
    return 1;
  auto do_register = reinterpret_cast<int (*)()>(
      dlsym(handle, "llvm_libc_dl_atfork_register"));
  CHECK(do_register != nullptr && do_register() == 0);
  // Registered after the object's, so it is the one that has to move down.
  CHECK(pthread_atfork(count_own, nullptr, nullptr) == 0);

  CHECK(fork_once());
  // prepare and parent of the object's handler
  CHECK(calls == 2);
  CHECK(own == 1);

  CHECK(dlclose(handle) == 0);
  CHECK(fork_once());
  CHECK(calls == 2);
  CHECK(own == 2);
  return failures != 0;
}
