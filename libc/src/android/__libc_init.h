//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __libc_init.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID___LIBC_INIT_H
#define LLVM_LIBC_SRC_ANDROID___LIBC_INIT_H

#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// The start of the structure bionic's crtbegin passes.
struct BionicStructors {
  void (**preinit_array)();
  void (**init_array)();
  // -1, the functions, then a null.
  void (**fini_array)();
};

[[noreturn]] void __libc_init(void *raw_args, void (*onexit)(),
                              int (*program)(int, char **, char **),
                              const BionicStructors *structors);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID___LIBC_INIT_H
