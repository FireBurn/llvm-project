//===-- Definition of Elf64_Off type --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_ELF64_OFF_H
#define LLVM_LIBC_TYPES_ELF64_OFF_H

#ifdef __ANDROID__
// As bionic, which takes this from the kernel: the tag and the underlying type
// are part of C++ names in Android's binaries.
#include <linux/elf.h>
#else
#include "../llvm-libc-macros/stdint-macros.h"

typedef uint64_t Elf64_Off;
#endif

#endif // LLVM_LIBC_TYPES_ELF64_OFF_H
