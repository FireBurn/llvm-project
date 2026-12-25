//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A library that reaches its thread locals at fixed offsets from the thread
/// pointer. With LIBC_TEST_HUGE they are more than there is room for.
///
//===----------------------------------------------------------------------===//

#define FIXED __attribute__((tls_model("initial-exec")))

extern "C" {
#ifdef LIBC_TEST_HUGE
FIXED __thread char llvm_libc_static_tls_huge[1 << 20];

char *llvm_libc_static_tls_address() { return llvm_libc_static_tls_huge; }
#else
FIXED __thread int llvm_libc_static_tls_counter = 42;
FIXED __thread int llvm_libc_static_tls_zero;

int llvm_libc_static_tls_bump() { return ++llvm_libc_static_tls_counter; }
int llvm_libc_static_tls_get_zero() { return llvm_libc_static_tls_zero; }
#endif
}
