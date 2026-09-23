//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Records that its initialiser has run, and reports its finaliser. See
/// init_order_test.cpp.
///
//===----------------------------------------------------------------------===//

extern "C" {

int llvm_libc_order_a_ready;

int llvm_libc_order_a_argc = -1;
char **llvm_libc_order_a_argv;
char **llvm_libc_order_a_envp;

void llvm_libc_order_a_init(int argc, char **argv, char **envp) {
  llvm_libc_order_a_ready = 1;
  llvm_libc_order_a_argc = argc;
  llvm_libc_order_a_argv = argv;
  llvm_libc_order_a_envp = envp;
}

// Placed in the array by hand, so that it is there whatever the compiler is
// configured to do with constructors.
__attribute__((section(".init_array"), used)) void (*llvm_libc_order_a_entry)(
    int, char **, char **) = llvm_libc_order_a_init;

void llvm_libc_order_a_finished();

__attribute__((section(".fini_array"), used)) void (
    *llvm_libc_order_a_fini_entry)() = llvm_libc_order_a_finished;
}
