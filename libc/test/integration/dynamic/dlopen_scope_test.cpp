//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests what the libraries that one dlopen brings in can see of each other:
/// each of them finds symbols in all the others, starting with the one that was
/// opened, though the program finds them in none.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>

using Call = int (*)();
using Find = void *(*)(void *, const char *);

extern "C" int main() {
  void *handle = dlopen(LIBC_TEST_DL_SCOPE, LIBC_TEST_DL_MODE | RTLD_LOCAL);
  CHECK(handle != nullptr);
  if (!handle)
    return 1;
  Call use = reinterpret_cast<Call>(dlsym(handle, "llvm_libc_scope_call_use"));
  Call ask = reinterpret_cast<Call>(dlsym(handle, "llvm_libc_scope_call_ask"));
  Find find = reinterpret_cast<Find>(dlsym(handle, "llvm_libc_scope_find"));
  CHECK(use && ask && find);
  if (failures)
    return 1;

  // A definition in a library the user was not linked against.
  CHECK(use() == 2);
  // Both define it, and the one that was opened comes first.
  CHECK(ask() == 9);

  void *provided = dlsym(handle, "llvm_libc_scope_provided");
  CHECK(provided != nullptr);
  CHECK(find(RTLD_DEFAULT, "llvm_libc_scope_provided") == provided);
  CHECK(find(RTLD_NEXT, "llvm_libc_scope_provided") == provided);
  // The next one is the other library's.
  void *next = find(RTLD_NEXT, "llvm_libc_scope_who");
  CHECK(next != nullptr);
  CHECK(next != dlsym(handle, "llvm_libc_scope_who"));

  CHECK(dlsym(RTLD_DEFAULT, "llvm_libc_scope_provided") == nullptr);
  CHECK(dlsym(RTLD_NEXT, "llvm_libc_scope_provided") == nullptr);
  return failures == 0 ? 0 : 1;
}
