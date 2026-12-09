//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// An object which registers fork handlers.
///
//===----------------------------------------------------------------------===//

extern "C" int __register_atfork(void (*)(), void (*)(), void (*)(), void *);

// The program counts the calls, so it can see them once this is gone.
extern "C" void llvm_libc_dl_atfork_count();

static void handler() { llvm_libc_dl_atfork_count(); }

extern "C" int llvm_libc_dl_atfork_register() {
  static int in_this_object;
  return __register_atfork(handler, handler, nullptr, &in_this_object);
}
