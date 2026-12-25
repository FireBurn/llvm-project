//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Lookup of a symbol by handle, which dlsym and dlvsym share
///
//===----------------------------------------------------------------------===//

#include "src/dlfcn/dl_lookup.h"

#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/mutex.h"
#include "src/__support/elf/bind.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/elf/scope.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dl_internal.h"
#include "src/dlfcn/dl_namespace.h"

namespace LIBC_NAMESPACE_DECL {
namespace dl {

// <dlfcn.h> states the two of these as values rather than in a header this
// can include, so they are named here rather than spelled out at the tests
// below.
static constexpr void *DEFAULT_HANDLE = nullptr;
static constexpr uintptr_t NEXT_HANDLE = static_cast<uintptr_t>(-1l);

// Where `symbol` of `module` is, which for an indirect function is what its
// resolver picks.
static void *address_of(const elf::Module &module, const ElfW(Sym) * symbol) {
  const ElfW(Addr) address = elf::symbol_address(module, *symbol);
  return reinterpret_cast<void *>(elf::symbol_is_ifunc(symbol->st_info)
                                      ? elf::SearchOrder::call_resolver(address)
                                      : address);
}

// The first module of the global scope at or after `from` which defines
// `name`. Returns nothing when none does.
static void *search_from(const elf::ModuleSet &set, size_t from,
                         const char *name, const char *version,
                         const Namespace *home) {
  for (size_t i = from; i < set.count; ++i) {
    // The global scope leaves out what was opened RTLD_LOCAL, and what is in a
    // namespace that the caller's does not share.
    if (set.mappings[i].local ||
        !namespace_sees_loaded(
            home, canonical(static_cast<Namespace *>(set.mappings[i].ns))))
      continue;
    const ElfW(Sym) *symbol =
        set.modules[i].symbols().lookup(name, version, version != nullptr);
    if (symbol == nullptr || symbol->st_shndx == SHN_UNDEF)
      continue;
    return address_of(set.modules[i], symbol);
  }
  return nullptr;
}

// The definition of `name` in the module at `index` or in anything it needs,
// searched breadth first the way a lookup through a handle goes. A library
// that only names others, as a compatibility stub does, finds its symbols in
// what it pulls in. With `after`, only what comes later in that order than the
// module at that index is looked at.
static constexpr size_t FROM_THE_START = static_cast<size_t>(-1);
static void *search_handle(const elf::ModuleSet &set, size_t index,
                           const char *name, const char *version,
                           size_t after = FROM_THE_START) {
  constexpr size_t LIMIT = 512;
  size_t queue[LIMIT];
  bool queued[LIMIT] = {};
  size_t head = 0;
  size_t tail = 0;
  if (index >= set.count)
    return nullptr;
  bool reached = after == FROM_THE_START;
  if (index >= LIMIT) {
    if (!reached)
      return nullptr;
    const ElfW(Sym) *symbol =
        set.modules[index].symbols().lookup(name, version, version != nullptr);
    if (symbol == nullptr || symbol->st_shndx == SHN_UNDEF)
      return nullptr;
    return address_of(set.modules[index], symbol);
  }
  queue[tail++] = index;
  queued[index] = true;
  while (head < tail) {
    const size_t owner = queue[head++];
    const elf::Module &module = set.modules[owner];
    if (reached) {
      const ElfW(Sym) *symbol =
          module.symbols().lookup(name, version, version != nullptr);
      if (symbol != nullptr && symbol->st_shndx != SHN_UNDEF)
        return address_of(module, symbol);
    }
    reached = reached || owner == after;
    module.for_each_needed([&](const char *needed) {
      const size_t i = elf::scope_internal::find_needed(set, owner, needed);
      if (i >= set.count || i >= LIMIT || queued[i])
        return;
      queued[i] = true;
      queue[tail++] = i;
    });
  }
  return nullptr;
}

void *lookup(void *handle, const char *name, ElfW(Addr) caller,
             const char *version) {
  elf::ModuleSet *modules = elf::process_modules();
  cpp::lock_guard lock(dl::dl_mutex);
  dl::clear_error();

  if (modules == nullptr || !modules->linked) {
    dl::set_error("dlsym is only available in a dynamically linked process");
    return nullptr;
  }
  elf::ModuleSet &set = *modules;
  if (name == nullptr) {
    dl::set_error("dlsym was given no symbol name");
    return nullptr;
  }

  // What the caller can see is what is in its own namespace.
  const Namespace *home = namespace_of_address(caller, true);

  size_t caller_index = set.count;
  for (size_t i = 0; i < set.count; ++i) {
    if (set.modules[i].contains(caller)) {
      caller_index = i;
      break;
    }
  }
  const bool caller_was_opened =
      caller_index >= set.static_count && caller_index < set.count;

  // Every module, in the order they were loaded, which is the order a lookup
  // through the program's own scope goes in. An object that was opened also
  // sees what was opened with it.
  if (handle == DEFAULT_HANDLE) {
    if (void *found = search_from(set, 0, name, version, home))
      return found;
    if (caller_was_opened)
      if (void *found = search_handle(set, elf::scope_root(set, caller_index),
                                      name, version))
        return found;
    dl::set_error("undefined symbol", name);
    return nullptr;
  }

  // Everything after whatever called, which is how a wrapper reaches the
  // definition it is standing in front of. For an object that was opened that
  // is first what was opened with it, some of which may have been loaded
  // before.
  if (reinterpret_cast<uintptr_t>(handle) == NEXT_HANDLE) {
    if (caller_was_opened)
      if (void *found = search_handle(set, elf::scope_root(set, caller_index),
                                      name, version, caller_index))
        return found;
    if (void *found = search_from(set, caller_index + 1, name, version, home))
      return found;
    dl::set_error("undefined symbol", name);
    return nullptr;
  }

  size_t index = 0;
  if (!dl::index_for(handle, index)) {
    dl::set_error("dlsym was given a handle that dlopen did not return");
    return nullptr;
  }

  // dlopen was given a null path for this handle, which asks for the main
  // program, and a lookup through that is a lookup through the whole of the
  // program's scope rather than the executable on its own.
  if (index == 0) {
    if (void *found = search_from(set, 0, name, version, home))
      return found;
    dl::set_error("undefined symbol", name);
    return nullptr;
  }

  if (void *found = search_handle(set, index, name, version))
    return found;
  dl::set_error("undefined symbol", name);
  return nullptr;
}

} // namespace dl
} // namespace LIBC_NAMESPACE_DECL
