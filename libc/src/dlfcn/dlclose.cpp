//===-- Implementation of dlclose -----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "dlclose.h"

#include "src/__support/CPP/mutex.h"
#include "src/__support/common.h"
#include "src/__support/elf/map_segments.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/fork_callbacks.h"
#include "src/dlfcn/dl_internal.h"
#include "src/link/_r_debug.h"
#include "src/link/link_maps.h"
#include "src/stdlib/exit_handler.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, dlclose, (void *handle)) {
  elf::ModuleSet *modules = elf::process_modules();
  cpp::lock_guard lock(dl::dl_mutex);
  dl::clear_error();

  size_t index = 0;
  if (modules == nullptr || !modules->linked || !dl::index_for(handle, index)) {
    dl::set_error("dlclose was given a handle that dlopen did not return");
    return -1;
  }
  elf::ModuleSet &set = *modules;
  if (set.references[index] == 0) {
    dl::set_error("shared object is already closed");
    return -1;
  }

  if (--set.references[index] != 0)
    return 0;

  // It stays, and is kept referred to so that a count which reached zero is
  // not taken for a module that is gone.
  if (set.mappings[index].nodelete) {
    set.references[index] = 1;
    return 0;
  }

  // The objects the process started with are never unloaded, so their count
  // is left where it is rather than allowed to reach zero.
  if (index < set.static_count) {
    set.references[index] = 1;
    return 0;
  }

  // Only the last module can be dropped from the set, since a handle is an
  // index into it and removing from the middle would renumber the rest. An
  // earlier one keeps its mapping until the process ends, which is allowed:
  // dlclose is not required to unload anything. Nor is it finalized, since
  // opening it again hands back the same module without initializing it.
  if (index + 1 == set.count) {
    elf::run_finalisers(set.modules[index]);
    call_exit_callbacks_in(set.mappings[index].reservation,
                           set.mappings[index].reservation_size);
    unregister_atfork_callbacks_in(set.mappings[index].reservation,
                                   set.mappings[index].reservation_size);
    // A finaliser may have opened something. Where that is this object it is
    // in use again, and otherwise it cannot be dropped from the middle.
    if (set.references[index] != 0) {
      elf::run_initialisers(set.modules[index]);
      return 0;
    }
    if (index + 1 != set.count) {
      set.mappings[index].finalised = true;
      return 0;
    }
    link::announce_link_maps(r_debug::RT_DELETE);
    // Whatever walks the modules without the load lock has to be out of this
    // one before it is unmapped, and cannot get in again once it is gone.
    cpp::lock_guard write(dl::dl_write_lock);
    link::remove_link_map(set, index, _r_debug);
    elf::set_module_count(set, index);
    elf::unmap_module(set.mappings[index]);
    // The index goes back to the next dlopen, which stamps what it puts there
    // with a later generation than any block a thread made for this one.
    ++set.generation;
    link::announce_link_maps(r_debug::RT_CONSISTENT);
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
