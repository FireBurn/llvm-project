//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A library whose initialiser opens another library, before the program's own
/// startup code has run.
///
//===----------------------------------------------------------------------===//

#include <dlfcn.h>

extern "C" {

void *llvm_libc_opened_in_init;

static void open_in_init() {
  llvm_libc_opened_in_init = dlopen(LIBC_TEST_DL_INIT_OBJECT, RTLD_NOW);
}

// Placed in the array by hand, so that it is there whatever the compiler is
// configured to do with constructors.
__attribute__((section(".init_array"),
               used)) void (*llvm_libc_open_in_init_entry)() = open_in_init;
}
