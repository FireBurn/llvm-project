//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// An object with a __cfi_check of its own.
///
//===----------------------------------------------------------------------===//

#include <stdint.h>

// What the last check was asked, for the program to read back.
extern "C" {
uint64_t llvm_libc_dl_cfi_type;
void *llvm_libc_dl_cfi_target;
void *llvm_libc_dl_cfi_diag;
int llvm_libc_dl_cfi_calls;

void __cfi_check(uint64_t type, void *target, void *diag) {
  llvm_libc_dl_cfi_type = type;
  llvm_libc_dl_cfi_target = target;
  llvm_libc_dl_cfi_diag = diag;
  ++llvm_libc_dl_cfi_calls;
}

void llvm_libc_dl_cfi_function() {}
}
