//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Library with only a DT_HASH table.
///
//===----------------------------------------------------------------------===//
/// \file
/// Linked with only a DT_HASH table. See sysv_hash_test.cpp.
///
//===----------------------------------------------------------------------===//

extern "C" {

int llvm_libc_sysv_value = 42;

int llvm_libc_sysv_function() { return llvm_libc_sysv_value + 1; }
}
