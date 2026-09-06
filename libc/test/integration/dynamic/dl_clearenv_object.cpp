//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Clears the environment when it is initialised. See init_environ_test.cpp.
///
//===----------------------------------------------------------------------===//

#include <stdlib.h>

extern "C" void llvm_libc_clearenv_init() { clearenv(); }

__attribute__((section(".init_array"), used)) static void (
    *llvm_libc_clearenv_entry)() = llvm_libc_clearenv_init;
