//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that what the initialiser of a library did to the environment is still
/// so in main, and that the locale is taken from the environment as it is then.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern char **environ;

static char LOCALE[] = "LC_ALL=C.UTF-8";
static char *replacement[] = {LOCALE, nullptr};

extern "C" int main() {
  CHECK(getenv("PATH") == nullptr);
  CHECK(environ == nullptr || *environ == nullptr);

  environ = replacement;
  const char *name = setlocale(LC_ALL, "");
  CHECK(name != nullptr);
  CHECK(name && strcmp(name, "C.UTF-8") == 0);
  return failures == 0 ? 0 : 1;
}
