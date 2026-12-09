//===-- Test __cfi_slowpath across loaded objects -------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The check must reach the __cfi_check of the object an address is in, let
/// objects without one through, abort for an address in none, and forget what
/// it knew about an object once that is unloaded.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>
#include <signal.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

extern "C" void __cfi_slowpath(uint64_t type, void *target);
extern "C" void __cfi_slowpath_diag(uint64_t type, void *target, void *diag);

static void unchecked() {}

static bool aborts(void *target) {
  pid_t child = fork();
  if (child == 0) {
    __cfi_slowpath(1, target);
    _exit(0);
  }
  int status = 0;
  return child > 0 && waitpid(child, &status, 0) == child &&
         WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT;
}

extern "C" int main() {
  void *handle = dlopen(LIBC_TEST_DL_CFI_OBJECT, RTLD_NOW);
  CHECK(handle != nullptr);
  if (!handle)
    return 1;
  void *function = dlsym(handle, "llvm_libc_dl_cfi_function");
  auto *type = static_cast<uint64_t *>(dlsym(handle, "llvm_libc_dl_cfi_type"));
  auto *target = static_cast<void **>(dlsym(handle, "llvm_libc_dl_cfi_target"));
  auto *diag = static_cast<void **>(dlsym(handle, "llvm_libc_dl_cfi_diag"));
  auto *calls = static_cast<int *>(dlsym(handle, "llvm_libc_dl_cfi_calls"));
  CHECK(function && type && target && diag && calls);
  if (!function || !type || !target || !diag || !calls)
    return 1;

  __cfi_slowpath(0x1234, function);
  CHECK(*calls == 1 && *type == 0x1234 && *target == function &&
        *diag == nullptr);
  // The second time the answer comes from the cache.
  int data = 0;
  __cfi_slowpath_diag(0x5678, function, &data);
  CHECK(*calls == 2 && *type == 0x5678 && *diag == &data);

  // The program itself has no __cfi_check.
  __cfi_slowpath(1, reinterpret_cast<void *>(&unchecked));
  CHECK(*calls == 2);

  CHECK(aborts(&data));
  void *page =
      mmap(nullptr, 4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  CHECK(page != MAP_FAILED && aborts(page));

  // Once the object is gone its addresses are in no object.
  CHECK(dlclose(handle) == 0);
  CHECK(aborts(function));
  return failures != 0;
}
