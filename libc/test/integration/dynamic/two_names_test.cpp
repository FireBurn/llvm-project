//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The program needs one library by two names, the second a link to the first.
/// It has to be loaded once.
///
//===----------------------------------------------------------------------===//

#include "check.h"

extern "C" int llvm_libc_times_initialised = 0;

extern "C" int main() {
  CHECK(llvm_libc_times_initialised == 1);
  return failures == 0 ? 0 : 1;
}
