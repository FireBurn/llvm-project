//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of android_getaddrinfofornet.
///
//===----------------------------------------------------------------------===//

#include "src/android/android_getaddrinfofornet.h"
#include "hdr/errno_macros.h"
#include "hdr/netdb_macros.h"
#include "hdr/types/struct_addrinfo.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/netdb/getaddrinfo.h"
#include "src/netdb/resolv/dns_proxy.h"

namespace LIBC_NAMESPACE_DECL {
// Android resolves names in netd, using the DNS settings of the network chosen
// by id. The mark is netd's to apply. Where there is no dnsproxyd this is
// getaddrinfo.

LLVM_LIBC_FUNCTION(int, android_getaddrinfofornet,
                   (const char *nodename, const char *servname,
                    const addrinfo *hints, unsigned netid, unsigned,
                    addrinfo **result)) {
  if (!result)
    return EAI_FAIL;
  *result = nullptr;
  if (!nodename || (hints && (hints->ai_flags & AI_NUMERICHOST)))
    return LIBC_NAMESPACE::getaddrinfo(nodename, servname, hints, result);
  if (hints && (hints->ai_flags & ~AI_MASK))
    return EAI_BADFLAGS;

  addrinfo numeric = hints ? *hints : addrinfo{};
  numeric.ai_flags |= AI_NUMERICHOST;
  if (LIBC_NAMESPACE::getaddrinfo(nodename, servname, &numeric, result) == 0)
    return 0;

  ErrorOr<int> status =
      resolv::ask_proxy(nodename, servname, hints, netid, result);
  if (status)
    return *status;
  // There is no socket to ask with, which is not the name server's fault.
  if (status.error() == EMFILE || status.error() == ENFILE ||
      status.error() == ENOMEM || status.error() == ENOBUFS) {
    libc_errno = status.error();
    return EAI_SYSTEM;
  }
  if (status.error() == ENOENT)
    return LIBC_NAMESPACE::getaddrinfo(nodename, servname, hints, result);
  return EAI_AGAIN;
}

} // namespace LIBC_NAMESPACE_DECL
