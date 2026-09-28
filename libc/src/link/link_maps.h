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

#ifndef LLVM_LIBC_SRC_LINK_LINK_MAPS_H
#define LLVM_LIBC_SRC_LINK_LINK_MAPS_H

#include "hdr/types/size_t.h"
#include "hdr/types/struct_r_debug.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace link {

// Puts the module dlopen has just added at `index` in the chain at debug.r_map,
// after the ones before it in the set. The loader, which is not in the set,
// stays last. No other link_map moves, as a program may hold on to the one
// dlinfo gave it. Does nothing if the loader has not made a chain.
void add_link_map(const elf::ModuleSet &set, size_t index,
                  struct r_debug &debug);

// Takes a module which add_link_map added out of the chain, before dlclose
// unmaps it.
void remove_link_map(const elf::ModuleSet &set, size_t index,
                     struct r_debug &debug);

// Tells a debugger, through the function at _r_debug.r_brk, that the module
// list is about to change (RT_ADD or RT_DELETE) or has settled
// (RT_CONSISTENT).
void announce_link_maps(int state);

} // namespace link
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_LINK_LINK_MAPS_H
