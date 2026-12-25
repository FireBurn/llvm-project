//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Three libraries. The first needs the others, and one of those uses the other
/// without being linked against it. See dlopen_scope_test.cpp.
///
//===----------------------------------------------------------------------===//

extern "C" {

#if defined(LIBC_TEST_SCOPE_USER)
int llvm_libc_scope_provided();
int llvm_libc_scope_who() { return 1; }
int llvm_libc_scope_use() { return llvm_libc_scope_provided(); }
int llvm_libc_scope_ask() { return llvm_libc_scope_who(); }
#elif defined(LIBC_TEST_SCOPE_PROVIDER)
int llvm_libc_scope_provided() { return 2; }
#else
int llvm_libc_scope_use();
int llvm_libc_scope_ask();
void *dlsym(void *, const char *);
int llvm_libc_scope_who() { return 9; }
int llvm_libc_scope_call_use() { return llvm_libc_scope_use(); }
int llvm_libc_scope_call_ask() { return llvm_libc_scope_ask(); }
// Not in place of a return, which would make the caller of this the caller of
// dlsym.
void *llvm_libc_scope_find(void *handle, const char *name) {
  void *volatile found = dlsym(handle, name);
  return found;
}
#endif
}
