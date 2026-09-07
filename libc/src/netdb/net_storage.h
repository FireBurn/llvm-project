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

#ifndef LLVM_LIBC_SRC_NETDB_NET_STORAGE_H
#define LLVM_LIBC_SRC_NETDB_NET_STORAGE_H

#include "src/__support/macros/config.h"
#include "src/netdb/entry_storage.h"
#include "src/netdb/resolv/networks.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// The storage of the calling thread, which the functions share, since each of
// them replaces what the last handed back.
EntryStorage<resolv::NetStorage, resolv::next_network> &net_storage();

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_NET_STORAGE_H
