//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Where a network entry is handed back from
///
//===----------------------------------------------------------------------===//

#include "src/netdb/net_storage.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

EntryStorage<resolv::NetStorage, resolv::next_network> &net_storage() {
  static LIBC_THREAD_LOCAL
      EntryStorage<resolv::NetStorage, resolv::next_network>
          storage;
  return storage;
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL
