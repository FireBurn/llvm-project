//===-- Definition of Elf64_Verdaux type ----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_ELF64_VERDAUX_H
#define LLVM_LIBC_TYPES_ELF64_VERDAUX_H

#ifdef __ANDROID__
// As bionic, which takes this from the kernel: the tag and the underlying type
// are part of C++ names in Android's binaries.
#include <linux/elf.h>
#else
#include "Elf64_Word.h"

typedef struct {
  Elf64_Word vda_name;
  Elf64_Word vda_next;
} Elf64_Verdaux;
#endif

#endif // LLVM_LIBC_TYPES_ELF64_VERDAUX_H
