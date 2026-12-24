//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// TLS descriptor resolvers
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_TLSDESC_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_TLSDESC_H

#include "src/__support/macros/properties/architectures.h"

#if defined(LIBC_TARGET_ARCH_IS_X86_64)

// A TLS descriptor is a function and an argument. Code reaching a thread
// local through one loads the descriptor's address into %rax, calls the
// function, and adds what comes back in %rax to the thread pointer. The
// function may change nothing else.
//
// For a module with a place in the static block the argument is already the
// offset. The COMDAT group gives the loader and libc one copy each.
asm(R"(
  .pushsection .text.__llvm_libc_tlsdesc_static,"axG",@progbits,__llvm_libc_tlsdesc_static,comdat
  .p2align 4
  .weak __llvm_libc_tlsdesc_static
  .hidden __llvm_libc_tlsdesc_static
  .type __llvm_libc_tlsdesc_static, @function
__llvm_libc_tlsdesc_static:
  endbr64
  movq 8(%rax), %rax
  ret
  .size __llvm_libc_tlsdesc_static, . - __llvm_libc_tlsdesc_static
  .popsection
)");

// For a weak symbol nothing defines. What it returns takes the thread pointer
// away again, which leaves the addend, so the address compares equal to null.
asm(R"(
  .pushsection .text.__llvm_libc_tlsdesc_weak,"axG",@progbits,__llvm_libc_tlsdesc_weak,comdat
  .p2align 4
  .weak __llvm_libc_tlsdesc_weak
  .hidden __llvm_libc_tlsdesc_weak
  .type __llvm_libc_tlsdesc_weak, @function
__llvm_libc_tlsdesc_weak:
  endbr64
  movq 8(%rax), %rax
  subq %fs:0, %rax
  ret
  .size __llvm_libc_tlsdesc_weak, . - __llvm_libc_tlsdesc_weak
  .popsection
)");

extern "C" void __llvm_libc_tlsdesc_static();
extern "C" void __llvm_libc_tlsdesc_weak();

#elif defined(LIBC_TARGET_ARCH_IS_AARCH64)

// A TLS descriptor is a function and an argument. Code reaching a thread
// local through one loads the descriptor's address into x0, calls the
// function, and adds what comes back in x0 to the thread pointer. The
// function may change nothing but x0, x1 and the flags.
//
// For a module with a place in the static block the argument is already the
// offset. The COMDAT group gives the loader and libc one copy each.
asm(R"(
  .pushsection .text.__llvm_libc_tlsdesc_static,"axG",@progbits,__llvm_libc_tlsdesc_static,comdat
  .p2align 2
  .weak __llvm_libc_tlsdesc_static
  .hidden __llvm_libc_tlsdesc_static
  .type __llvm_libc_tlsdesc_static, %function
__llvm_libc_tlsdesc_static:
  // Reached by an indirect branch, so it needs a landing pad where BTI is
  // enforced. Spelled as a hint so that any assembler takes it.
  hint #34 // bti c
  ldr x0, [x0, #8]
  ret
  .size __llvm_libc_tlsdesc_static, . - __llvm_libc_tlsdesc_static
  .popsection
)");

// For a weak symbol nothing defines. What it returns takes the thread pointer
// away again, which leaves the addend, so the address compares equal to null.
asm(R"(
  .pushsection .text.__llvm_libc_tlsdesc_weak,"axG",@progbits,__llvm_libc_tlsdesc_weak,comdat
  .p2align 2
  .weak __llvm_libc_tlsdesc_weak
  .hidden __llvm_libc_tlsdesc_weak
  .type __llvm_libc_tlsdesc_weak, %function
__llvm_libc_tlsdesc_weak:
  hint #34 // bti c
  ldr x0, [x0, #8]
  mrs x1, tpidr_el0
  sub x0, x0, x1
  ret
  .size __llvm_libc_tlsdesc_weak, . - __llvm_libc_tlsdesc_weak
  .popsection
)");

extern "C" void __llvm_libc_tlsdesc_static();
extern "C" void __llvm_libc_tlsdesc_weak();

#elif defined(LIBC_TARGET_ARCH_IS_ANY_RISCV)

// A TLS descriptor is a function and an argument. Code reaching a thread
// local through one loads the descriptor's address into a0, calls the function
// with t0 as the link register, and adds what comes back in a0 to the thread
// pointer. The function may change nothing but a0 and t0.
//
// For a module with a place in the static block the argument is already the
// offset. The COMDAT group gives the loader and libc one copy each.
asm(R"(
  .pushsection .text.__llvm_libc_tlsdesc_static,"axG",@progbits,__llvm_libc_tlsdesc_static,comdat
  .p2align 2
  .weak __llvm_libc_tlsdesc_static
  .hidden __llvm_libc_tlsdesc_static
  .type __llvm_libc_tlsdesc_static, @function
__llvm_libc_tlsdesc_static:
  ld a0, 8(a0)
  jr t0
  .size __llvm_libc_tlsdesc_static, . - __llvm_libc_tlsdesc_static
  .popsection
)");

// For a weak symbol nothing defines. What it returns takes the thread pointer
// away again, which leaves the addend, so the address compares equal to null.
asm(R"(
  .pushsection .text.__llvm_libc_tlsdesc_weak,"axG",@progbits,__llvm_libc_tlsdesc_weak,comdat
  .p2align 2
  .weak __llvm_libc_tlsdesc_weak
  .hidden __llvm_libc_tlsdesc_weak
  .type __llvm_libc_tlsdesc_weak, @function
__llvm_libc_tlsdesc_weak:
  ld a0, 8(a0)
  sub a0, a0, tp
  jr t0
  .size __llvm_libc_tlsdesc_weak, . - __llvm_libc_tlsdesc_weak
  .popsection
)");

extern "C" void __llvm_libc_tlsdesc_static();
extern "C" void __llvm_libc_tlsdesc_weak();

#endif

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_TLSDESC_H
