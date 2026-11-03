//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Joins the entries that two sources have for one group.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_GRP_GROUP_MERGER_H
#define LLVM_LIBC_SRC_GRP_GROUP_MERGER_H

#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_group.h"
#include "src/__support/CPP/span.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/nss/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {
namespace grp {

// What nss::lookup uses for [SUCCESS=merge]. The members of the group are those
// of both entries. The rest is that of the first one.
class GroupMerger {
  struct group *entry;
  cpp::span<char> buffer;
  // A copy of the entry so far, in memory of its own.
  char *memory = nullptr;
  struct group kept = {};
  bool no_room = false;

  LIBC_INLINE static size_t count(char *const *members) {
    size_t n = 0;
    while (members != nullptr && members[n] != nullptr)
      ++n;
    return n;
  }

  LIBC_INLINE static bool contains(char *const *members, size_t n,
                                   const char *name) {
    for (size_t i = 0; i < n; ++i)
      if (cpp::string_view(members[i]) == name)
        return true;
    return false;
  }

  LIBC_INLINE static size_t strings_size(const struct group &from) {
    size_t size = internal::string_length(from.gr_name) +
                  internal::string_length(from.gr_passwd) + 2;
    for (size_t i = 0, n = count(from.gr_mem); i < n; ++i)
      size += internal::string_length(from.gr_mem[i]) + 1;
    return size;
  }

  // The most that write() uses for the two.
  LIBC_INLINE static size_t size_of(const struct group &first,
                                    char *const *more) {
    size_t size = strings_size(first) + alignof(char *);
    for (size_t i = 0, n = count(more); i < n; ++i)
      size += internal::string_length(more[i]) + 1;
    return size + (count(first.gr_mem) + count(more) + 1) * sizeof(char *);
  }

  // Writes |first| with the members of |more| added to |out|, which has room
  // for size_of() bytes and holds nothing that is read here.
  LIBC_INLINE static void write(struct group &to, char *out,
                                const struct group &first, char *const *more) {
    const size_t skew = reinterpret_cast<uintptr_t>(out) % alignof(char *);
    char **members = reinterpret_cast<char **>(
        out + (skew == 0 ? 0 : alignof(char *) - skew));
    const size_t first_count = count(first.gr_mem);
    const size_t more_count = count(more);
    char *text =
        reinterpret_cast<char *>(members + first_count + more_count + 1);
    auto copy = [&text](const char *from) {
      const size_t size = internal::string_length(from) + 1;
      inline_memcpy(text, from, size);
      char *copied = text;
      text += size;
      return copied;
    };
    to.gr_name = copy(first.gr_name);
    to.gr_passwd = copy(first.gr_passwd);
    to.gr_gid = first.gr_gid;
    size_t n = 0;
    for (size_t i = 0; i < first_count; ++i)
      members[n++] = copy(first.gr_mem[i]);
    for (size_t i = 0; i < more_count; ++i)
      if (!contains(members, n, more[i]))
        members[n++] = copy(more[i]);
    members[n] = nullptr;
    to.gr_mem = members;
  }

public:
  LIBC_INLINE GroupMerger(struct group *entry, cpp::span<char> buffer)
      : entry(entry), buffer(buffer) {}
  LIBC_INLINE ~GroupMerger() { ::free(memory); }
  GroupMerger(const GroupMerger &) = delete;
  GroupMerger &operator=(const GroupMerger &) = delete;

  LIBC_INLINE bool out_of_room() const { return no_room; }

  // Copies the entry, as the next source is given the same buffer. Without
  // memory the walk ends with what there is.
  LIBC_INLINE bool keep() {
    char *fresh = static_cast<char *>(::malloc(size_of(*entry, nullptr)));
    if (fresh == nullptr)
      return false;
    write(kept, fresh, *entry, nullptr);
    ::free(memory);
    memory = fresh;
    return true;
  }

  // Adds the members of the entry that was just found to the kept one. An
  // entry for a different group has nothing to add.
  LIBC_INLINE nss::Status join() {
    if (entry->gr_gid != kept.gr_gid ||
        cpp::string_view(entry->gr_name) != kept.gr_name) {
      restore();
      return nss::SUCCESS;
    }
    if (size_of(kept, entry->gr_mem) > buffer.size()) {
      no_room = true;
      return nss::RETURN;
    }
    // The members to add are in the buffer that the result goes to.
    struct group added;
    char *copy = static_cast<char *>(::malloc(size_of(*entry, nullptr)));
    if (copy == nullptr) {
      restore();
      return nss::SUCCESS;
    }
    write(added, copy, *entry, nullptr);
    write(*entry, buffer.data(), kept, added.gr_mem);
    ::free(copy);
    return nss::SUCCESS;
  }

  // Puts the kept entry back.
  LIBC_INLINE void restore() {
    if (size_of(kept, nullptr) > buffer.size())
      no_room = true;
    else
      write(*entry, buffer.data(), kept, nullptr);
  }
};

} // namespace grp
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_GRP_GROUP_MERGER_H
