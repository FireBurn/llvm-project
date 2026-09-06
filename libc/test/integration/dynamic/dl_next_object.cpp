//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Calls dlsym with RTLD_NEXT from inside a library, which is searched from
/// the library onwards. See dlsym_test.cpp.
///
//===----------------------------------------------------------------------===//

#define RTLD_NEXT_HANDLE (reinterpret_cast<void *>(-1L))

extern "C" {

void *dlsym(void *, const char *);

void *llvm_libc_dl_next(const char *name) {
  return dlsym(RTLD_NEXT_HANDLE, name);
}
}
