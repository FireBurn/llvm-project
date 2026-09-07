//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Where a host entry is handed back from
///
//===----------------------------------------------------------------------===//

#include "src/netdb/hosts_storage.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

EntryStorage<resolv::HostsStorage, resolv::next_host> &hosts_storage() {
  static LIBC_THREAD_LOCAL EntryStorage<resolv::HostsStorage, resolv::next_host>
      storage;
  return storage;
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL
