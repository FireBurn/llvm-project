//===-- Test the standard streams through __sF ----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// An old bionic program reaches stderr as __sF + 2 * 152 bytes. Writing
/// there must be writing to stderr.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <stdio.h>
#include <unistd.h>

extern "C" char __sF[];

static FILE *old_stream(int index) {
  return reinterpret_cast<FILE *>(__sF + 152 * index);
}

extern "C" int main() {
  CHECK(old_stream(0) == stdin);
  CHECK(old_stream(1) == stdout);
  CHECK(old_stream(2) == stderr);
  CHECK(fileno(old_stream(2)) == 2);

  int ends[2];
  CHECK(pipe(ends) == 0);
  CHECK(dup2(ends[1], 1) == 1);
  CHECK(fputs("through __sF", old_stream(1)) >= 0);
  CHECK(fflush(stdout) == 0);
  char got[32] = {};
  CHECK(read(ends[0], got, sizeof(got)) == 12);
  CHECK(got[0] == 't' && got[11] == 'F');
  return failures != 0;
}
