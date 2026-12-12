//===-- Linker namespaces for the startup linker ----------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The namespaces a program starts in, taken from Android's ld.config.txt.
/// Libraries are found in the namespace of whatever needs them, so that two
/// namespaces may each have their own copy of one.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_STARTUP_NAMESPACES_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_STARTUP_NAMESPACES_H

#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/elf/ld_config_namespaces.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dl_namespace.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

static_assert(MAX_CONFIG_NAMESPACES <= 64, "one bit each in a word");

// Everything about the namespaces of a process. It is too large for a stack
// and outlives the loader, so it is built in memory mapped for it.
struct StartupNamespaces {
  static constexpr size_t POOL_SIZE = 256 * 1024;

  NamespaceConfig config;
  char pool[POOL_SIZE];
  dl::Namespace namespaces[MAX_CONFIG_NAMESPACES];
  dl::NamespaceLink links[MAX_CONFIG_LINKS];
  // For each module, the namespace it was loaded into, and a bit for each
  // namespace which counts it as loaded.
  uint8_t home[MAX_PROCESS_MODULES];
  uint64_t visible[MAX_PROCESS_MODULES];
  // Modules every other may bind to: the executable, what was preloaded and
  // what the loader added for itself.
  bool global[MAX_PROCESS_MODULES];

  LIBC_INLINE explicit StartupNamespaces(const char *program)
      : config(program, pool, POOL_SIZE) {}

  // Turns what was read into the structures dlopen works with. The first is
  // the default namespace.
  LIBC_INLINE void build() {
    for (size_t i = 0; i < config.namespace_count(); ++i) {
      const ConfigNamespace &from = config.namespace_at(i);
      dl::Namespace &ns = namespaces[i];
      ns.name = const_cast<char *>(from.name);
      ns.isolated = from.isolated;
      ns.exported = from.visible;
      ns.shared_from = nullptr;
      ns.ld_library_path = nullptr;
      ns.default_library_path = text(from.search_paths);
      ns.permitted_paths = text(from.permitted_paths);
      ns.links = nullptr;
      ns.next = i + 1 < config.namespace_count() ? &namespaces[i + 1] : nullptr;
    }
    // Backwards, so that each list comes out in the order of the file.
    for (size_t i = config.link_count(); i > 0; --i) {
      const ConfigLink &from = config.link_at(i - 1);
      dl::NamespaceLink &link = links[i - 1];
      link.target = &namespaces[from.to];
      link.sonames =
          from.allow_all ? nullptr : const_cast<char *>(from.shared_libs);
      link.next = namespaces[from.from].links;
      namespaces[from.from].links = &link;
    }
  }

  LIBC_INLINE size_t index_of(const dl::Namespace *ns) const {
    return static_cast<size_t>(ns - namespaces);
  }

  // The namespace called `name`, or the default one where there is none.
  LIBC_INLINE size_t find(const char *name) const {
    for (size_t i = 0; i < config.namespace_count(); ++i)
      if (equal(namespaces[i].name, name))
        return i;
    return 0;
  }

  // Whether `link` lets the library called `soname` through.
  LIBC_INLINE static bool allows(const dl::NamespaceLink &link,
                                 const char *soname) {
    if (link.sonames == nullptr)
      return true;
    const char *p = link.sonames;
    while (*p != '\0') {
      size_t i = 0;
      while (p[i] != '\0' && p[i] != ':' && p[i] == soname[i])
        ++i;
      if ((p[i] == '\0' || p[i] == ':') && soname[i] == '\0')
        return true;
      while (*p != '\0' && *p != ':')
        ++p;
      if (*p == ':')
        ++p;
    }
    return false;
  }

  LIBC_INLINE static bool equal(const char *a, const char *b) {
    if (a == nullptr || b == nullptr)
      return false;
    for (; *a == *b; ++a, ++b)
      if (*a == '\0')
        return true;
    return false;
  }

private:
  LIBC_INLINE static char *text(const char *value) {
    return value[0] != '\0' ? const_cast<char *>(value) : nullptr;
  }
};

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_STARTUP_NAMESPACES_H
