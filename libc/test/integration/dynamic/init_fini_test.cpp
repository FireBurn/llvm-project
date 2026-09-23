//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that DT_INIT runs before the init array and DT_FINI after the fini
/// array. The program returns nonzero if any check fails.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>
#include <unistd.h>

extern "C" {
// Exported by the program for the object to write into, since the object is
// unmapped before its finalisers can be looked at.
int llvm_libc_host_fini_count;
int llvm_libc_host_fini_order[4];

// What the DT_INIT of the program itself was given.
static int host_argc = -1;
static char **host_argv;
static char **host_envp;

void llvm_libc_host_init(int argc, char **argv, char **envp) {
  host_argc = argc;
  host_argv = argv;
  host_envp = envp;
}

// Runs before that, and leaves something else in the argument registers.
static void before(int, char **, char **) { write(-1, nullptr, 0); }
__attribute__((section(".preinit_array"),
               used)) static void (*before_entry)(int, char **,
                                                  char **) = before;
}

extern "C" int main(int argc, char **argv, char **envp) {
  CHECK(host_argc == argc);
  CHECK(host_argv == argv);
  CHECK(host_envp == envp);

  void *handle = dlopen(LIBC_TEST_DL_INIT_OBJECT, RTLD_NOW);
  CHECK(handle != nullptr);
  if (!handle)
    return 1;

  int *count = static_cast<int *>(dlsym(handle, "llvm_libc_dl_init_count"));
  int *order = static_cast<int *>(dlsym(handle, "llvm_libc_dl_init_order"));
  CHECK(count != nullptr && order != nullptr);
  if (count && order) {
    CHECK(*count == 2);
    // DT_INIT first, then the init array.
    CHECK(order[0] == 1);
    CHECK(order[1] == 2);
  }

  // DT_INIT and the functions in the array are given what main is.
  const int *first_argc =
      static_cast<int *>(dlsym(handle, "llvm_libc_dl_first_argc"));
  char ***first_argv =
      static_cast<char ***>(dlsym(handle, "llvm_libc_dl_first_argv"));
  char ***first_envp =
      static_cast<char ***>(dlsym(handle, "llvm_libc_dl_first_envp"));
  CHECK(first_argc != nullptr && *first_argc == argc);
  CHECK(first_argv != nullptr && *first_argv == argv);
  CHECK(first_envp != nullptr && *first_envp == envp);
  const int *init_argc =
      static_cast<int *>(dlsym(handle, "llvm_libc_dl_init_argc"));
  char ***init_argv =
      static_cast<char ***>(dlsym(handle, "llvm_libc_dl_init_argv"));
  char ***init_envp =
      static_cast<char ***>(dlsym(handle, "llvm_libc_dl_init_envp"));
  CHECK(init_argc != nullptr && *init_argc == argc);
  CHECK(init_argv != nullptr && *init_argv == argv);
  CHECK(init_envp != nullptr && *init_envp == envp);

  CHECK(llvm_libc_host_fini_count == 0);
  CHECK(dlclose(handle) == 0);
  CHECK(llvm_libc_host_fini_count == 2);
  // The fini array first, then DT_FINI.
  CHECK(llvm_libc_host_fini_order[0] == 3);
  CHECK(llvm_libc_host_fini_order[1] == 4);
  return failures == 0 ? 0 : 1;
}
