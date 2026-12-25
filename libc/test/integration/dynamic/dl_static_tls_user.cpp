//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A library that reaches another's thread local without knowing it to be at a
/// fixed offset.
///
//===----------------------------------------------------------------------===//

extern "C" {
extern __thread int llvm_libc_static_tls_counter;

int llvm_libc_static_tls_read() { return llvm_libc_static_tls_counter; }
}
