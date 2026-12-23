//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that dlerror names the library or the symbol that made dlopen fail.
/// The program returns nonzero if any check fails.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <dlfcn.h>
#include <string.h>

extern "C" int main() {
  CHECK(dlopen(LIBC_TEST_DL_MISSING_OBJECT, RTLD_NOW) == nullptr);
  const char *error = dlerror();
  CHECK(error != nullptr && strstr(error, LIBC_TEST_DL_ABSENT_NAME) != nullptr);

  // Nothing defines what this object uses.
  CHECK(dlopen(LIBC_TEST_DL_USER, RTLD_NOW) == nullptr);
  error = dlerror();
  CHECK(error != nullptr && strstr(error, "llvm_libc_") != nullptr);
  CHECK(error != nullptr && strstr(error, "undefined symbol") != nullptr);

  return failures == 0 ? 0 : 1;
}
