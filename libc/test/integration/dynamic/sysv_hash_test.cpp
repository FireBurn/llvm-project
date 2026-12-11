//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Test of symbol lookup through DT_HASH.
///
//===----------------------------------------------------------------------===//
/// \file
/// Symbols are found in a library that has a System V hash table and no GNU
/// one, as the JDK's vendor builds do.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>

extern "C" {
extern int llvm_libc_sysv_value;
int llvm_libc_sysv_function();
}

extern "C" int main() {
  // Bound when the program was linked.
  CHECK(llvm_libc_sysv_value == 42);
  CHECK(llvm_libc_sysv_function() == 43);

  // Looked up by name afterwards.
  void *function = dlsym(RTLD_DEFAULT, "llvm_libc_sysv_function");
  CHECK(function != nullptr);
  CHECK(function == reinterpret_cast<void *>(&llvm_libc_sysv_function));
  CHECK(dlsym(RTLD_DEFAULT, "llvm_libc_sysv_missing") == nullptr);
  return failures == 0 ? 0 : 1;
}
