//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A library may refer to a weak thread local that nothing defines. It still
/// loads, and through a TLS descriptor the address is null.
///
//===----------------------------------------------------------------------===//

#include "check.h"

extern "C" int *llvm_libc_absent_address();
extern "C" int llvm_libc_weak_tls_loaded();

extern "C" int main() {
  CHECK(llvm_libc_weak_tls_loaded() == 1);
#ifdef LIBC_TEST_DESCRIPTOR
  CHECK(llvm_libc_absent_address() == nullptr);
#endif
  return failures == 0 ? 0 : 1;
}
