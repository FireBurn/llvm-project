//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Reading of an address that is written as numbers
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NETDB_RESOLV_NUMERIC_ADDRESS_H
#define LLVM_LIBC_SRC_NETDB_RESOLV_NUMERIC_ADDRESS_H

#include "hdr/sys_socket_macros.h"
#include "hdr/types/struct_in6_addr.h"
#include "hdr/types/struct_in_addr.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/net/address.h"
#include "src/string/memory_utils/inline_memcpy.h"

namespace LIBC_NAMESPACE_DECL {
namespace resolv {

// Reads |text| as an address of |family| into |bytes|, which has room for
// sixteen. Returns false if it is not one.
LIBC_INLINE bool read_numeric(int family, cpp::string_view text,
                              unsigned char *bytes) {
  if (family == AF_INET) {
    struct in_addr address;
    if (!net::str_to_ipv4(text, address))
      return false;
    inline_memcpy(bytes, &address, sizeof(address));
    return true;
  }
  if (family == AF_INET6) {
    struct in6_addr address;
    if (!net::str_to_ipv6(text, address))
      return false;
    inline_memcpy(bytes, &address, sizeof(address));
    return true;
  }
  return false;
}

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_RESOLV_NUMERIC_ADDRESS_H
