//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of gethostbyname2
///
//===----------------------------------------------------------------------===//

#include "src/netdb/gethostbyname2.h"

#include "hdr/sys_socket_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/__h_errno_location.h"
#include "src/netdb/hostent_storage.h"

namespace LIBC_NAMESPACE_DECL {

// The answer is kept in storage the library owns, which the next lookup from
// this thread overwrites. That is what this interface has always been, and
// why getaddrinfo replaced it.
LLVM_LIBC_FUNCTION(struct hostent *, gethostbyname2,
                   (const char *name, int af)) {
  return netdb::fill_hostent(name, af, netdb::hostent_storage(),
                             *internal::h_errno_location_impl());
}

} // namespace LIBC_NAMESPACE_DECL
