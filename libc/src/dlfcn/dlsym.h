//===-- Implementation header of dlsym --------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_DLFCN_DLSYM_H
#define LLVM_LIBC_SRC_DLFCN_DLSYM_H

#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

void *dlsym(void *__restrict, const char *__restrict);

namespace internal {
void *dlsym_impl(void *__restrict handle, const char *__restrict name);

// The same for a lookup made by the code at `caller`, which RTLD_NEXT needs.
void *dlsym_in(void *__restrict handle, const char *__restrict name,
               ElfW(Addr) caller);
} // namespace internal

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_DLFCN_DLSYM_H
