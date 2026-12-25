//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A library whose initialiser and finaliser call back into the program.
///
//===----------------------------------------------------------------------===//

extern "C" {
extern int llvm_libc_initialised;
extern int llvm_libc_finalised;
void llvm_libc_in_initialiser();
void llvm_libc_in_finaliser();

int llvm_libc_reopen_answer() { return 7; }

static void init() {
  ++llvm_libc_initialised;
  llvm_libc_in_initialiser();
}
static void fini() {
  ++llvm_libc_finalised;
  llvm_libc_in_finaliser();
}

__attribute__((section(".init_array"),
               used)) void (*llvm_libc_init_entry)() = init;
__attribute__((section(".fini_array"),
               used)) void (*llvm_libc_fini_entry)() = fini;
}
