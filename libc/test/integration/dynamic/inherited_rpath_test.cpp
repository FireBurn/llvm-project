//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The DT_RPATH of a library is used for what the libraries it needs need in
/// turn, whether it is loaded at startup or opened.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#ifdef LIBC_TEST_DL_RPATH
#include <dlfcn.h>

extern "C" int main() {
  void *handle = dlopen(LIBC_TEST_DL_RPATH, RTLD_NOW);
  CHECK(handle != nullptr);
  if (!handle)
    return 1;
  auto outer =
      reinterpret_cast<int (*)()>(dlsym(handle, "llvm_libc_rpath_outer"));
  CHECK(outer != nullptr && outer() == 3);
  return failures == 0 ? 0 : 1;
}
#else
extern "C" int llvm_libc_rpath_outer();

extern "C" int main() {
  CHECK(llvm_libc_rpath_outer() == 3);
  return failures == 0 ? 0 : 1;
}
#endif
