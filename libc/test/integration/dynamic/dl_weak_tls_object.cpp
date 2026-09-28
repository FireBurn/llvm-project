//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Refers to a thread local that nothing defines. See weak_tls_test.cpp.
///
//===----------------------------------------------------------------------===//

extern __thread int llvm_libc_absent_thread_local __attribute__((weak));

extern "C" int *llvm_libc_absent_address() {
  return &llvm_libc_absent_thread_local;
}

extern "C" int llvm_libc_weak_tls_loaded() { return 1; }
