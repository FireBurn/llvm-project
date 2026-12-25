//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Running the finalisers of loaded objects.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_FINALISE_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_FINALISE_H

#include "hdr/types/size_t.h"
#include "src/__support/elf/module.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// Runs the finalisers of modules[first, count) in the reverse of the order
// they were initialised in, leaving out the executable and anything closed.
LIBC_INLINE void finalise_range(const elf::ModuleSet &set, size_t first,
                                size_t count) {
  constexpr size_t MAX_ORDERED = MAX_PROCESS_MODULES;
  if (count <= first)
    return;
  if (count - first > MAX_ORDERED) {
    for (size_t i = count; i > first; --i)
      if (i - 1 != 0 && set.references[i - 1] != 0 &&
          !set.mappings[i - 1].finalised)
        elf::run_finalisers(set.modules[i - 1]);
    return;
  }
  size_t order[MAX_ORDERED];
  bool visited[MAX_ORDERED];
  elf::init_order(set.modules, first, count, order, visited);
  for (size_t i = count - first; i > 0; --i) {
    size_t index = order[i - 1];
    if (index != 0 && set.references[index] != 0 &&
        !set.mappings[index].finalised)
      elf::run_finalisers(set.modules[index]);
  }
}

// The finalisers of the shared objects still loaded, which run after the
// executable's own: those opened later and never closed first, then those
// loaded at startup, each in the reverse of the order they were initialised in.
LIBC_INLINE void call_module_finalisers() {
  elf::ModuleSet *set = elf::process_modules();
  if (set == nullptr || !set->linked)
    return;
  finalise_range(*set, set->static_count, set->count);
  finalise_range(*set, 0, set->static_count);
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_FINALISE_H
