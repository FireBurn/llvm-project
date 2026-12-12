//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that the library exports __timezone, __daylight and __tzname as the
/// same variables as timezone, daylight and tzname, since binaries built
/// against glibc refer to them by those names and fail to load without them.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <time.h>

extern "C" {
extern long __timezone;
extern int __daylight;
extern char *__tzname[2];
}

extern "C" int main() {
  // Taken through volatile, since the compiler takes two different names for
  // two different variables and folds the comparison away.
  long *volatile zone = &timezone;
  long *volatile zone_alias = &__timezone;
  int *volatile dst = &daylight;
  int *volatile dst_alias = &__daylight;
  char **volatile names = tzname;
  char **volatile names_alias = __tzname;
  CHECK(zone_alias == zone);
  CHECK(dst_alias == dst);
  CHECK(names_alias == names);

  // A change through one is seen through the other.
  tzset();
  const long before = timezone;
  CHECK(__timezone == before);
  return failures == 0 ? 0 : 1;
}
