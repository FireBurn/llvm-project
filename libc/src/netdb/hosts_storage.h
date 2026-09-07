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

#ifndef LLVM_LIBC_SRC_NETDB_HOSTS_STORAGE_H
#define LLVM_LIBC_SRC_NETDB_HOSTS_STORAGE_H

#include "src/__support/macros/config.h"
#include "src/netdb/entry_storage.h"
#include "src/netdb/resolv/hosts.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// What gethostent of the calling thread read out of the file, which the next
// read replaces. It is separate from the storage gethostbyname uses, since
// walking the file must not disturb an answer a lookup handed back.
EntryStorage<resolv::HostsStorage, resolv::next_host> &hosts_storage();

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_HOSTS_STORAGE_H
