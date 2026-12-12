//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of Elf32_Relr type.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_ELF32_RELR_H
#define LLVM_LIBC_TYPES_ELF32_RELR_H

#include "../llvm-libc-macros/stdint-macros.h"

#ifdef __ANDROID__
#include "Elf32_Word.h"
typedef Elf32_Word Elf32_Relr; // as bionic has it
#else
typedef uint32_t Elf32_Relr;
#endif

#endif // LLVM_LIBC_TYPES_ELF32_RELR_H
