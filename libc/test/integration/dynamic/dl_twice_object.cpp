//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Counts how often it is initialised. See two_names_test.cpp.
///
//===----------------------------------------------------------------------===//

extern "C" {

extern int llvm_libc_times_initialised;

void llvm_libc_twice_init() { ++llvm_libc_times_initialised; }

__attribute__((section(".init_array"),
               used)) void (*llvm_libc_twice_entry)() = llvm_libc_twice_init;
}
