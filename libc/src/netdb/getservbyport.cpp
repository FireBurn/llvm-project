//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getservbyport
///
//===----------------------------------------------------------------------===//

#include "src/netdb/getservbyport.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/resolv/services.h"
#include "src/netdb/serv_storage.h"

namespace LIBC_NAMESPACE_DECL {

// The port is given in the order the wire uses, which is how the entry
// carries it, so it is compared as it arrives.
LLVM_LIBC_FUNCTION(struct servent *, getservbyport,
                   (int port, const char *proto)) {
  return resolv::serv_by_port(port, proto, internal::serv_storage().answer());
}

} // namespace LIBC_NAMESPACE_DECL
