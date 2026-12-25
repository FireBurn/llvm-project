//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A library that needs the one whose finaliser calls back into the program.
///
//===----------------------------------------------------------------------===//

extern "C" {
int llvm_libc_reopen_answer();

int llvm_libc_reopen_user_answer() { return llvm_libc_reopen_answer() + 1; }
}
