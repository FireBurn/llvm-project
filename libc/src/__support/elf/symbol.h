//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Symbol lookup in a loaded ELF module
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_SYMBOL_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_SYMBOL_H

#include "hdr/elf_macros.h"
#include "hdr/elf_proxy.h"
#include "hdr/link_macros.h"
#include "hdr/stdint_proxy.h"
#include "src/__support/elf/hash.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// Whether two names are the same. A null one is like no other. The loader
// runs this before it has relocated itself, so it calls nothing.
LIBC_INLINE bool same_name(const char *a, const char *b) {
  if (a == nullptr || b == nullptr)
    return false;
  for (; *a == *b; ++a, ++b)
    if (*a == '\0')
      return true;
  return false;
}

// Set in a DT_VERSYM entry when the definition is not its name's default
// version.
constexpr uint16_t VERSYM_HIDDEN = 0x8000;

// The header of a DT_GNU_HASH table, followed by the Bloom filter, the bucket
// array and the hash array.
struct GnuHashHeader {
  uint32_t nbuckets;
  // Symbols below this index are not in the hash table at all.
  uint32_t symoffset;
  uint32_t bloom_size;
  uint32_t bloom_shift;
};

// Looks names up in one module's .dynsym using its DT_GNU_HASH table, or its
// DT_HASH table when that is all it has. Prebuilt libraries made with
// --hash-style=sysv, as some vendor builds of the JDK are, carry only the
// latter.
//
// With a GNU hash the Bloom filter is checked first. It can only give a false
// positive, never a false negative, so a miss there is conclusive and skips the
// chain walk entirely. That is the whole reason GNU hash is faster than
// DT_HASH.
class GnuSymbolTable {
public:
  LIBC_INLINE constexpr GnuSymbolTable() = default;
  LIBC_INLINE GnuSymbolTable(const void *hash_table, const ElfW(Sym) * symtab,
                             const char *strtab,
                             const uint16_t *versym = nullptr,
                             const ElfW(Verdef) *verdef = nullptr)
      : symtab_(symtab), strtab_(strtab), versym_(versym), verdef_(verdef) {
    if (hash_table == nullptr)
      return;
    header_ = static_cast<const GnuHashHeader *>(hash_table);
    bloom_ = reinterpret_cast<const ElfW(Addr) *>(header_ + 1);
    buckets_ = reinterpret_cast<const uint32_t *>(bloom_ + header_->bloom_size);
    chain_ = buckets_ + header_->nbuckets;
  }

  // A table over a DT_HASH section: nbucket and nchain, then the buckets and
  // the chains, all 32 bits wide.
  LIBC_INLINE static GnuSymbolTable
  from_sysv_hash(const void *hash_table, const ElfW(Sym) * symtab,
                 const char *strtab, const uint16_t *versym = nullptr,
                 const ElfW(Verdef) *verdef = nullptr) {
    GnuSymbolTable table(nullptr, symtab, strtab, versym, verdef);
    if (hash_table == nullptr)
      return table;
    const auto *words = static_cast<const uint32_t *>(hash_table);
    table.sysv_nbuckets_ = words[0];
    table.sysv_nchain_ = words[1];
    table.buckets_ = words + 2;
    table.chain_ = table.buckets_ + words[0];
    return table;
  }

  LIBC_INLINE constexpr bool empty() const {
    return header_ == nullptr && buckets_ == nullptr;
  }

  // Returns the matching symbol, or nullptr. Defined only for names this
  // module actually exports; callers walk modules in search order themselves.
  //
  // A module can define a name more than once, under different versions, with
  // the older ones marked hidden. A reference which names no version gets the
  // default one, so a hidden definition is only returned when it is the only
  // one there is.
  //
  // A reference which names a version, as one from a module that links
  // against a versioned library does, passes it as `version` and gets the
  // definition under that name. A module which defines no versions at all
  // satisfies any version, and when the module has the name but not that
  // version the default definition stands in, so a mismatch binds as it did
  // before versions were looked at rather than failing the load.
  //
  // `exact` is for a request which asks for that version and nothing else, as
  // dlvsym does. Then a definition under another version does not stand in.
  LIBC_INLINE const ElfW(Sym) * lookup(const char *name,
                                       const char *version = nullptr,
                                       bool exact = false) const {
    if (buckets_ != nullptr && header_ == nullptr)
      return lookup_sysv(name, version, exact);
    if (header_ == nullptr || header_->nbuckets == 0)
      return nullptr;

    const uint32_t hash = gnu_hash(name);
    if (!bloom_may_contain(hash))
      return nullptr;

    uint32_t index = buckets_[hash % header_->nbuckets];
    if (index < header_->symoffset)
      return nullptr;

    Candidates found;
    for (;; ++index) {
      const uint32_t entry = chain_[index - header_->symoffset];
      // The low bit is the end-of-chain marker, so it is masked out of the
      // comparison rather than being part of the hash.
      if ((entry | 1) == (hash | 1) && matches(index, name))
        if (const ElfW(Sym) *symbol = consider(index, version, exact, found))
          return symbol;
      if (entry & 1)
        return found.fallback != nullptr ? found.fallback : found.hidden;
    }
  }

  // How many symbols .dynsym holds. The section header is not mapped, so the
  // count is worked out from the hash table: every symbol at or above
  // symoffset is on exactly one chain, and the chains end at the highest
  // index there is.
  LIBC_INLINE uint32_t count() const {
    if (header_ == nullptr)
      return buckets_ != nullptr ? sysv_nchain_ : 0;
    uint32_t last = 0;
    for (uint32_t i = 0; i < header_->nbuckets; ++i)
      if (buckets_[i] > last)
        last = buckets_[i];
    // An object which exports nothing has only empty buckets, and no chains.
    if (last < header_->symoffset)
      return header_->symoffset;
    // Walk to the end of the chain the highest bucket starts.
    while ((chain_[last - header_->symoffset] & 1) == 0)
      ++last;
    return last + 1;
  }

  LIBC_INLINE const ElfW(Sym) * symbol(uint32_t index) const {
    return symtab_ == nullptr ? nullptr : &symtab_[index];
  }

  LIBC_INLINE const char *name(uint32_t index) const {
    if (symtab_ == nullptr || strtab_ == nullptr)
      return nullptr;
    return strtab_ + symtab_[index].st_name;
  }

private:
  struct Candidates {
    const ElfW(Sym) *hidden = nullptr;
    const ElfW(Sym) *fallback = nullptr;
  };

  // Weighs one symbol whose name matched. Returns it when it is the answer,
  // and otherwise notes it in `found` as something to fall back on.
  LIBC_INLINE const ElfW(Sym) * consider(uint32_t index, const char *version,
                                         bool exact, Candidates &found) const {
    if (version != nullptr && versym_ != nullptr && verdef_ != nullptr &&
        version_is(versym_[index] & ~VERSYM_HIDDEN, version))
      return &symtab_[index];
    const bool versioned =
        version != nullptr && versym_ != nullptr && verdef_ != nullptr;
    // Another version stands in only for a reference that can take one.
    if (!(exact && versioned)) {
      if (versym_ == nullptr || (versym_[index] & VERSYM_HIDDEN) == 0) {
        if (!versioned)
          return &symtab_[index];
        if (found.fallback == nullptr)
          found.fallback = &symtab_[index];
      } else if (found.hidden == nullptr) {
        found.hidden = &symtab_[index];
      }
    }
    return nullptr;
  }

  // The DT_HASH walk. Unlike a GNU hash table, this one lists every symbol,
  // the undefined references among them, and those are not definitions.
  LIBC_INLINE const ElfW(Sym) *
      lookup_sysv(const char *name, const char *version, bool exact) const {
    if (sysv_nbuckets_ == 0)
      return nullptr;
    Candidates found;
    for (uint32_t index = buckets_[sysv_hash(name) % sysv_nbuckets_];
         index != STN_UNDEF && index < sysv_nchain_; index = chain_[index]) {
      if (symtab_[index].st_shndx == SHN_UNDEF || !matches(index, name))
        continue;
      if (const ElfW(Sym) *symbol = consider(index, version, exact, found))
        return symbol;
    }
    return found.fallback != nullptr ? found.fallback : found.hidden;
  }

  // Whether version number `ndx` of this module is the one called `version`.
  LIBC_INLINE bool version_is(uint16_t ndx, const char *version) const {
    if (ndx < 2)
      return false;
    const ElfW(Verdef) *def = verdef_;
    for (;;) {
      if (def->vd_ndx == ndx) {
        const auto *aux = reinterpret_cast<const ElfW(Verdaux) *>(
            reinterpret_cast<const char *>(def) + def->vd_aux);
        const char *candidate = strtab_ + aux->vda_name;
        for (const char *want = version; *candidate == *want;
             ++candidate, ++want)
          if (*candidate == '\0')
            return true;
        return false;
      }
      if (def->vd_next == 0)
        return false;
      def = reinterpret_cast<const ElfW(Verdef) *>(
          reinterpret_cast<const char *>(def) + def->vd_next);
    }
  }

  LIBC_INLINE bool bloom_may_contain(uint32_t hash) const {
    if (header_->bloom_size == 0)
      return true;
    constexpr uint32_t BITS = 8 * sizeof(ElfW(Addr));
    const ElfW(Addr) word = bloom_[(hash / BITS) % header_->bloom_size];
    const ElfW(Addr) mask = (ElfW(Addr))1 << (hash % BITS) |
                            (ElfW(Addr))1
                                << ((hash >> header_->bloom_shift) % BITS);
    return (word & mask) == mask;
  }

  LIBC_INLINE bool matches(uint32_t index, const char *name) const {
    return same_name(strtab_ + symtab_[index].st_name, name);
  }

  const GnuHashHeader *header_ = nullptr;
  const ElfW(Addr) *bloom_ = nullptr;
  const uint32_t *buckets_ = nullptr;
  const uint32_t *chain_ = nullptr;
  // Set instead of header_ and bloom_ when the module has only DT_HASH.
  uint32_t sysv_nbuckets_ = 0;
  uint32_t sysv_nchain_ = 0;
  const ElfW(Sym) *symtab_ = nullptr;
  const char *strtab_ = nullptr;
  const uint16_t *versym_ = nullptr;
  const ElfW(Verdef) *verdef_ = nullptr;
};

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_SYMBOL_H
