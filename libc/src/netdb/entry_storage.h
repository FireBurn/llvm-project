//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The entry that the functions of a database return a pointer to.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NETDB_ENTRY_STORAGE_H
#define LLVM_LIBC_SRC_NETDB_ENTRY_STORAGE_H

#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// |NEXT| reads the next entry of the database into a |Storage|.
template <typename Storage, auto NEXT> class EntryStorage {
  Storage storage;
  // For the answers to other questions, so that asking one does not disturb
  // the enumeration.
  Storage other;
  // Whether the entry in the storage is the one to return next.
  bool pending = false;

public:
  // The storage for an entry that was looked up by name or number.
  LIBC_INLINE Storage &answer() { return other; }

  // Forgets the entry that was put back, for an enumeration that starts again.
  LIBC_INLINE void restart() { pending = false; }

  LIBC_INLINE auto next() {
    if (!pending)
      return NEXT(storage);
    pending = false;
    return &storage.entry;
  }

  // Makes next() return the same entry again, for a caller whose buffer was too
  // small for it.
  LIBC_INLINE void put_back() { pending = true; }
};

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_ENTRY_STORAGE_H
