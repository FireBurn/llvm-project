//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Release of a list of addresses
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NETDB_FREE_ADDRESSES_H
#define LLVM_LIBC_SRC_NETDB_FREE_ADDRESSES_H

#include "hdr/func/free.h"
#include "hdr/types/struct_addrinfo.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Each record was allocated with the address it points at, so giving the
// record back gives that back too. The name is its own allocation, and only
// the first record has one.
LIBC_INLINE void free_addresses(struct addrinfo *list) {
  while (list != nullptr) {
    struct addrinfo *next = list->ai_next;
    ::free(list->ai_canonname);
    ::free(list);
    list = next;
  }
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_FREE_ADDRESSES_H
