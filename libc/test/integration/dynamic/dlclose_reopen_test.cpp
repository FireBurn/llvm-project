//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Opens a library from the finaliser of one that is being closed.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>

using Call = int (*)();

extern "C" {
int llvm_libc_initialised = 0;
int llvm_libc_finalised = 0;
}

static const char *to_open_first = nullptr;
static const char *to_open = nullptr;
static void *opened = nullptr;

extern "C" void llvm_libc_in_initialiser() {
  const char *path = to_open_first;
  to_open_first = nullptr;
  if (path)
    CHECK(dlopen(path, RTLD_NOW) != nullptr);
}

extern "C" void llvm_libc_in_finaliser() {
  if (to_open)
    opened = dlopen(to_open, RTLD_NOW);
  to_open = nullptr;
}

extern "C" int main() {
  void *handle = dlopen(LIBC_TEST_DL_REOPEN, RTLD_NOW);
  CHECK(handle != nullptr);
  to_open = LIBC_TEST_DL_OBJECT;
  CHECK(dlclose(handle) == 0);
  CHECK(llvm_libc_initialised == 1 && llvm_libc_finalised == 1);
  // What the finaliser opened is still there.
  CHECK(opened != nullptr);
  CHECK(opened != nullptr && dlsym(opened, "llvm_libc_dl_add") != nullptr);

  // Opened again, the first is initialised again.
  handle = dlopen(LIBC_TEST_DL_REOPEN, RTLD_NOW);
  CHECK(handle != nullptr);
  CHECK(llvm_libc_initialised == 2);
  Call answer =
      reinterpret_cast<Call>(dlsym(handle, "llvm_libc_reopen_answer"));
  CHECK(answer != nullptr && answer() == 7);

  // Close it the same way again, then open a library that needs it. That
  // initialises it again and counts as a use of it. What its initialiser opens
  // is initialised once.
  CHECK(dlclose(opened) == 0);
  to_open = LIBC_TEST_DL_OBJECT;
  CHECK(dlclose(handle) == 0);
  CHECK(llvm_libc_finalised == 2);
  to_open_first = LIBC_TEST_DL_REOPEN_COPY;
  void *user = dlopen(LIBC_TEST_DL_REOPEN_USER, RTLD_NOW);
  CHECK(user != nullptr);
  CHECK(llvm_libc_initialised == 4);
  CHECK(dlclose(handle) == 0);
  return failures == 0 ? 0 : 1;
}
