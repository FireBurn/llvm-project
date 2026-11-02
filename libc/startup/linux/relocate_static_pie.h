//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Relocation of a static PIE by itself
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_STARTUP_LINUX_RELOCATE_STATIC_PIE_H
#define LLVM_LIBC_STARTUP_LINUX_RELOCATE_STATIC_PIE_H

#include "hdr/elf_macros.h"
#include "hdr/elf_proxy.h"
#include "hdr/link_macros.h"
#include "hdr/stdint_proxy.h"
#include "src/__support/elf/self_relocate.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

extern "C" {
// Not weak, since a weak symbol is reached through the GOT, which is what
// this is about to relocate.
[[gnu::visibility("hidden")]] extern const ElfW(Ehdr) __ehdr_start; // NOLINT
}

namespace LIBC_NAMESPACE_DECL {

// A program linked with -static-pie has nothing to relocate it, as the loader
// does for one it runs. The pointers in its data still hold the addresses it
// was linked for until this adds to them where it was put. Nothing before this
// may use a pointer from the data, so it keeps to the stack and registers.
LIBC_INLINE void relocate_static_pie() {
  // The image is linked at address zero.
  uintptr_t base = reinterpret_cast<uintptr_t>(&__ehdr_start);
  const ElfW(Phdr) *phdr =
      reinterpret_cast<const ElfW(Phdr) *>(base + __ehdr_start.e_phoff);
  const ElfW(Dyn) *dynamic = nullptr;
  for (ElfW(Half) i = 0; i < __ehdr_start.e_phnum; ++i) {
    // A program with an interpreter is relocated by it before it runs, and
    // doing it twice would corrupt what RELR adds to.
    if (phdr[i].p_type == PT_INTERP)
      return;
    if (phdr[i].p_type == PT_DYNAMIC)
      dynamic = reinterpret_cast<const ElfW(Dyn) *>(base + phdr[i].p_vaddr);
  }
  if (dynamic)
    elf::self_relocate(dynamic, base);
}

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_STARTUP_LINUX_RELOCATE_STATIC_PIE_H
