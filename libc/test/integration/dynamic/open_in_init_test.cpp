//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that a library opened by an initialiser which runs before main is
/// given the program's arguments. The program returns nonzero if any check
/// fails.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>

extern "C" {
extern void *llvm_libc_opened_in_init;

// The opened library records into these.
int llvm_libc_host_fini_count;
int llvm_libc_host_fini_order[4];
}

extern "C" int main(int argc, char **argv, char **envp) {
  void *handle = llvm_libc_opened_in_init;
  CHECK(handle != nullptr);
  if (!handle)
    return 1;
  const int *init_argc =
      static_cast<int *>(dlsym(handle, "llvm_libc_dl_init_argc"));
  char ***init_argv =
      static_cast<char ***>(dlsym(handle, "llvm_libc_dl_init_argv"));
  char ***init_envp =
      static_cast<char ***>(dlsym(handle, "llvm_libc_dl_init_envp"));
  CHECK(init_argc != nullptr && *init_argc == argc);
  CHECK(init_argv != nullptr && *init_argv == argv);
  CHECK(init_envp != nullptr && *init_envp == envp);
  return failures == 0 ? 0 : 1;
}
