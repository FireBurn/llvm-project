//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Cross-library control flow integrity checks.
///
//===----------------------------------------------------------------------===//

#include "src/android/cfi.h"

#include "hdr/types/size_t.h"
#include "src/__support/CPP/mutex.h"
#include "src/__support/OSUtil/io.h"
#include "src/__support/abort_message.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/optimization.h"
#include "src/dlfcn/dl_internal.h"
#include "src/stdlib/abort.h"

namespace LIBC_NAMESPACE_DECL {
namespace cfi {

using CheckFn = void (*)(uint64_t, void *, void *);

namespace {

// Calls through a vtable of another library land here every time, so the last
// answers are kept for each thread, one per page: a page belongs to at most one
// object. An entry is good until an object is loaded or unloaded.
struct Cached {
  uintptr_t page;
  size_t generation;
  CheckFn check;
  bool valid;
};

} // anonymous namespace

static constexpr size_t CACHE_SIZE = 64;
static constexpr unsigned PAGE_SHIFT = 12;
static LIBC_THREAD_LOCAL Cached cache[CACHE_SIZE];

[[noreturn]] static void fail() {
  constexpr const char *WHAT = "CFI: call to an address in no loaded object";
  write_to_stderr(WHAT);
  write_to_stderr("\n");
  abort_message::set(WHAT);
  LIBC_NAMESPACE::abort();
}

// Finds the object holding `address` and its __cfi_check, null if it has none.
static bool find_check(elf::ModuleSet &set, uintptr_t address, CheckFn &check) {
  // Not dl_mutex, which dlopen holds while it runs initialisers.
  cpp::lock_guard lock(dl::dl_write_lock);
  for (size_t i = 0; i < set.count; ++i) {
    const elf::Module &module = set.modules[i];
    if (!module.contains(address))
      continue;
    const ElfW(Sym) *symbol = module.symbols().lookup("__cfi_check");
    check =
        symbol != nullptr && symbol->st_shndx != SHN_UNDEF
            ? reinterpret_cast<CheckFn>(module.load_bias() + symbol->st_value)
            : nullptr;
    return true;
  }
  return false;
}

void slowpath(uint64_t call_site_type, void *target, void *diag_data) {
  elf::ModuleSet *modules = elf::process_modules();
  // A static program has one object and nothing to ask it about.
  if (modules == nullptr || !modules->linked)
    return;

  uintptr_t address = reinterpret_cast<uintptr_t>(target);
#ifdef LIBC_TARGET_ARCH_IS_AARCH64
  // The top byte may carry a memory tag.
  address &= (uintptr_t(1) << 56) - 1;
#endif
  const uintptr_t page = address >> PAGE_SHIFT;
  const size_t generation =
      __atomic_load_n(&modules->generation, __ATOMIC_ACQUIRE);
  Cached &entry = cache[page % CACHE_SIZE];

  CheckFn check = nullptr;
  if (LIBC_LIKELY(entry.valid && entry.page == page &&
                  entry.generation == generation)) {
    check = entry.check;
  } else {
    if (!find_check(*modules, address, check))
      fail();
    entry = {page, generation, check, true};
  }
  if (check != nullptr)
    check(call_site_type, target, diag_data);
}

} // namespace cfi
} // namespace LIBC_NAMESPACE_DECL
