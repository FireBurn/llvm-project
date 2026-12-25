//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A module opened with RTLD_LOCAL is not part of the global scope: a lookup
/// through RTLD_DEFAULT does not find its symbols, and neither does a module
/// opened later that was not linked against it. It is seen by itself and by
/// what needs it.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_SCOPE_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_SCOPE_H

#include "hdr/types/size_t.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dl_namespace.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

namespace scope_internal {

// The module that `from` means by the library `needed`: one in its own
// namespace, or one it shares, if there is such a module, and otherwise one in
// a namespace it was linked to for that name. Returns set.count where there is
// none, as for a library that was never loaded.
LIBC_INLINE size_t find_needed(const ModuleSet &set, size_t from,
                               const char *needed) {
  const dl::Namespace *home =
      dl::canonical(static_cast<dl::Namespace *>(set.mappings[from].ns));
  for (int pass = 0; pass < 2; ++pass) {
    for (size_t i = 0; i < set.count; ++i) {
      if (!set.modules[i].goes_by(needed))
        continue;
      const dl::Namespace *owner =
          dl::canonical(static_cast<dl::Namespace *>(set.mappings[i].ns));
      if (pass == 0 ? dl::namespace_sees_loaded(home, owner)
                    : dl::namespace_provides(home, owner, needed))
        return i;
    }
  }
  return set.count;
}

// Calls `visit` with the index of `root` and of every module it needs,
// directly or not, once each. What a module needs is only followed where
// `enter` accepts that module. `seen` has `set.count` entries and is cleared
// here.
template <typename F, typename G>
LIBC_INLINE void for_each_dependency(const ModuleSet &set, size_t root,
                                     bool *seen, size_t *queue, F visit,
                                     G enter) {
  for (size_t i = 0; i < set.count; ++i)
    seen[i] = false;
  size_t head = 0;
  size_t tail = 0;
  queue[tail++] = root;
  seen[root] = true;
  while (head < tail) {
    const size_t at = queue[head++];
    visit(at);
    if (at != root && !enter(at))
      continue;
    set.modules[at].for_each_needed([&](const char *needed) {
      const size_t i = find_needed(set, at, needed);
      if (i == set.count || seen[i])
        return;
      seen[i] = true;
      queue[tail++] = i;
    });
  }
}

} // namespace scope_internal

// Whether any module in the set was opened RTLD_LOCAL.
LIBC_INLINE bool any_local(const ModuleSet &set) {
  for (size_t i = 0; i < set.count; ++i)
    if (set.mappings[i].local)
      return true;
  return false;
}

// Whether some module is in a namespace that `requester` is not in.
LIBC_INLINE bool any_other_namespace(const ModuleSet &set, size_t requester) {
  const dl::Namespace *home =
      dl::canonical(static_cast<dl::Namespace *>(set.mappings[requester].ns));
  for (size_t i = 0; i < set.count; ++i)
    if (dl::canonical(static_cast<dl::Namespace *>(set.mappings[i].ns)) != home)
      return true;
  return false;
}

#ifdef __ANDROID__
// Whether a module is the executable or is marked DF_1_GLOBAL.
LIBC_INLINE bool always_global(const ModuleSet &set, size_t index) {
  return index == 0 ||
         (set.modules[index].dynamic().value(DT_FLAGS_1).value_or(0) &
          DF_1_GLOBAL) != 0;
}

// Whether a module is in the global group, which also has what was opened with
// RTLD_GLOBAL. Android searches the group before everything else, libc
// included, so that an object in it can interpose on libc.
LIBC_INLINE bool in_global_group(const ModuleSet &set, size_t index) {
  return set.mappings[index].opened_global || always_global(set, index);
}
#endif

// The module whose dependencies the module at `index` looks symbols up in,
// after the global scope: the one that was opened when it was loaded. Once that
// has gone, as its later generation or its absence tells, the module itself.
LIBC_INLINE size_t scope_root(const ModuleSet &set, size_t index) {
  if (index < set.static_count)
    return index;
  const size_t root = set.mappings[index].opened_by;
  if (root < set.static_count || root >= set.count ||
      set.mappings[root].generation > set.mappings[index].generation ||
      dl::canonical(static_cast<dl::Namespace *>(set.mappings[root].ns)) !=
          dl::canonical(static_cast<dl::Namespace *>(set.mappings[index].ns)))
    return index;
  return root;
}

// Marks in `hidden` (set.count entries) the modules that `requester` cannot
// see: the local ones it does not need, and the ones in other namespaces that
// it does not need.
LIBC_INLINE void hide_from(const ModuleSet &set, size_t requester,
                           bool *hidden) {
  const dl::Namespace *home =
      dl::canonical(static_cast<dl::Namespace *>(set.mappings[requester].ns));
  for (size_t i = 0; i < set.count; ++i)
    hidden[i] =
        set.mappings[i].local ||
        !dl::namespace_sees_loaded(
            home,
            dl::canonical(static_cast<dl::Namespace *>(set.mappings[i].ns)));
#ifdef __ANDROID__
  for (size_t i = 0; i < set.count; ++i)
    if (!set.mappings[i].local && always_global(set, i))
      hidden[i] = false;
#endif
  if (!any_local(set) && !any_other_namespace(set, requester))
    return;
  bool *seen = static_cast<bool *>(__builtin_alloca(set.count));
  size_t *queue =
      static_cast<size_t *>(__builtin_alloca(set.count * sizeof(size_t)));
  // A library borrowed from another namespace is seen, but what it needs there
  // is not: otherwise this namespace would bind to the other one's copy of a
  // library it has its own of. bionic stops at the same place.
  scope_internal::for_each_dependency(
      set, requester, seen, queue, [&](size_t i) { hidden[i] = false; },
      [&](size_t i) {
        return dl::namespace_sees_loaded(
            home,
            dl::canonical(static_cast<dl::Namespace *>(set.mappings[i].ns)));
      });
}

// Makes `root` and what it needs part of the global scope, which is what
// opening a module already loaded with RTLD_GLOBAL does.
LIBC_INLINE void make_global(ModuleSet &set, size_t root) {
  bool *seen = static_cast<bool *>(__builtin_alloca(set.count));
  size_t *queue =
      static_cast<size_t *>(__builtin_alloca(set.count * sizeof(size_t)));
  scope_internal::for_each_dependency(
      set, root, seen, queue, [&](size_t i) { set.mappings[i].local = false; },
      [](size_t) { return true; });
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_SCOPE_H
