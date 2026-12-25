//===-- Static thread local storage for opened modules ----------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Places modules opened by dlopen in the room each thread's block has left.
///
/// Code built for the initial exec model has the offset of a thread local from
/// the thread pointer in its GOT, so the module that defines it needs the same
/// place in every thread, those already running included.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_STATIC_TLS_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_STATIC_TLS_H

#include "hdr/elf_macros.h"
#include "hdr/link_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/elf/module.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/elf/tls_layout.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// Whether the module reaches a thread local at a fixed offset.
LIBC_INLINE bool needs_static_tls(const Module &module) {
  return (module.dynamic().value(DT_FLAGS).value_or(0) & DF_STATIC_TLS) != 0;
}

// Gives each module from `first` on that has thread locals an offset in the
// room left, for as long as there is any. A module that gets none keeps an
// offset of zero, which is never one that is given out: libc has thread locals
// of its own and is there from the start.
LIBC_INLINE void place_static_tls(ModuleSet &set, size_t first) {
  // How far from the thread pointer the blocks reach.
  size_t reach = 0;
  size_t limit = 0;
  size_t max_alignment = TLS_SURPLUS_ALIGNMENT;
  for (size_t i = 0; i < first; ++i) {
    if (i == set.static_count)
      limit = reach + set.tls_surplus;
    const ElfW(Phdr) *tls = set.modules[i].tls();
    if (tls == nullptr || (i >= set.static_count && set.tls_offsets[i] == 0))
      continue;
    const intptr_t offset = set.tls_offsets[i];
    const size_t end = TLS_VARIANT_2
                           ? static_cast<size_t>(-offset)
                           : static_cast<size_t>(offset) + tls->p_memsz;
    if (end > reach)
      reach = end;
    if (i < set.static_count && tls->p_align > max_alignment)
      max_alignment = tls->p_align;
  }
  if (first == set.static_count)
    limit = reach + set.tls_surplus;

  for (size_t i = first; i < set.count; ++i) {
    const ElfW(Phdr) *tls = set.modules[i].tls();
    if (tls == nullptr || tls->p_align > max_alignment ||
        tls->p_memsz > limit - reach)
      continue;
    const size_t start = TLS_VARIANT_2
                             ? round_up(reach + tls->p_memsz, tls->p_align)
                             : round_up(reach, tls->p_align);
    const size_t end = TLS_VARIANT_2 ? start : start + tls->p_memsz;
    if (end > limit)
      continue;
    set.tls_offsets[i] = TLS_VARIANT_2 ? -static_cast<intptr_t>(start)
                                       : static_cast<intptr_t>(start);
    reach = end;
  }
}

// Writes the initial values of the modules from `first` on that were placed so
// into the block of the thread whose thread pointer is `tp`. The room is zero
// to begin with.
LIBC_INLINE void copy_static_tls(const ModuleSet &set, size_t first,
                                 uintptr_t tp) {
  const size_t count = module_count(set);
  const Module *modules = __atomic_load_n(&set.modules, __ATOMIC_ACQUIRE);
  const MappedModule *mappings =
      __atomic_load_n(&set.mappings, __ATOMIC_ACQUIRE);
  const intptr_t *offsets = __atomic_load_n(&set.tls_offsets, __ATOMIC_ACQUIRE);
  for (size_t i = first; i < count; ++i) {
    if (!__atomic_load_n(&mappings[i].static_tls, __ATOMIC_ACQUIRE))
      continue;
    const ElfW(Phdr) *tls = modules[i].tls();
    inline_memcpy(
        reinterpret_cast<void *>(tp + static_cast<uintptr_t>(offsets[i])),
        reinterpret_cast<const void *>(modules[i].load_bias() + tls->p_vaddr),
        tls->p_filesz);
  }
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_STATIC_TLS_H
