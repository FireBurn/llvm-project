//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The list of modules a debugger reads
///
//===----------------------------------------------------------------------===//

#include "src/link/link_maps.h"

#include "hdr/link_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/elf/link_map_chain.h"
#include "src/__support/elf/map_segments.h"
#include "src/link/_r_debug.h"

namespace LIBC_NAMESPACE_DECL {
namespace link {

void add_link_map(const elf::ModuleSet &set, size_t index,
                  struct r_debug &debug) {
  if (index == 0 || debug.r_map == nullptr)
    return;
  struct link_map *previous = debug.r_map;
  for (size_t i = 1; i < index && previous->l_next != nullptr; ++i)
    previous = previous->l_next;

  struct link_map *map = elf::link_map_in(set.mappings[index], set.page_size);
  elf::describe_module(set.modules[index], /*is_executable=*/false, *map);
  map->l_prev = previous;
  map->l_next = previous->l_next;
  if (map->l_next != nullptr)
    map->l_next->l_prev = map;
  previous->l_next = map;
}

void remove_link_map(const elf::ModuleSet &set, size_t index,
                     struct r_debug &debug) {
  if (index == 0 || debug.r_map == nullptr)
    return;
  struct link_map *map = elf::link_map_in(set.mappings[index], set.page_size);
  // Opened before there was a chain to add it to.
  if (map->l_prev == nullptr)
    return;
  map->l_prev->l_next = map->l_next;
  if (map->l_next != nullptr)
    map->l_next->l_prev = map->l_prev;
}

void announce_link_maps(int state) {
  if (_r_debug.r_map == nullptr)
    return;
  _r_debug.r_state = static_cast<decltype(_r_debug.r_state)>(state);
  reinterpret_cast<void (*)()>(_r_debug.r_brk)();
}

} // namespace link
} // namespace LIBC_NAMESPACE_DECL
