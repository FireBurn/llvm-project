//===-- Test of the exit handler register at entry
//-------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The ABI passes a function for the program to run at exit in one register
/// at entry, which is null when there is none. glibc's startup code hands
/// that register on to __libc_start_main, which calls it at exit, so a loader
/// that leaves anything else there makes such a program jump to garbage.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <stdint.h>

extern "C" volatile uintptr_t saved_entry_register;
extern "C" void test_entry();

// The program is entered here, as glibc's own startup code would be, and the
// register is kept before anything can change it.
#if defined(__x86_64__)
__asm__(".text\n"
        ".globl test_entry\n"
        ".type test_entry,@function\n"
        "test_entry:\n"
        "  mov %rdx, saved_entry_register(%rip)\n"
        "  jmp _start\n"
        ".size test_entry,.-test_entry\n");
#elif defined(__aarch64__)
__asm__(".text\n"
        ".globl test_entry\n"
        ".type test_entry,%function\n"
        "test_entry:\n"
        "  adrp x9, saved_entry_register\n"
        "  str x0, [x9, :lo12:saved_entry_register]\n"
        "  b _start\n"
        ".size test_entry,.-test_entry\n");
#elif defined(__riscv)
__asm__(".text\n"
        ".globl test_entry\n"
        ".type test_entry,@function\n"
        "test_entry:\n"
        "  lla t0, saved_entry_register\n"
        "  sd a0, 0(t0)\n"
        "  j _start\n"
        ".size test_entry,.-test_entry\n");
#endif

// Nonzero until the entry code has run, so a missing store is also a failure.
extern "C" volatile uintptr_t saved_entry_register = 1;

extern "C" int main() {
  CHECK(saved_entry_register == 0);
  return failures == 0 ? 0 : 1;
}
