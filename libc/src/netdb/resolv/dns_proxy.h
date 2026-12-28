//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Client for netd's name resolver, reached through dnsproxyd.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NETDB_RESOLV_DNS_PROXY_H
#define LLVM_LIBC_SRC_NETDB_RESOLV_DNS_PROXY_H

#include "hdr/types/struct_addrinfo.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/CPP/stringstream.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace resolv {

// Writes the request for a name, up to and with the byte that ends it. Returns
// false for a name the resolver cannot be asked for: one that is too long, or
// that holds a character the resolver gives a meaning to.
bool write_proxy_command(cpp::StringStream &command, const char *nodename,
                         const char *servname, const addrinfo *hints,
                         unsigned netid);

// Sends a request over a connected socket and reads the answer. Returns what
// getaddrinfo would. The records in `result` are given back with
// free_addresses, and there are none where it returns an error.
int exchange_with_proxy(int fd, cpp::string_view command, addrinfo **result);

// Resolves a name in netd, using the DNS settings of the network chosen by
// id, or of the caller's default network where that is zero. Returns what
// getaddrinfo would, or the error that kept the resolver from being reached.
// The records in `result` are given back with free_addresses.
ErrorOr<int> ask_proxy(const char *nodename, const char *servname,
                       const addrinfo *hints, unsigned netid,
                       addrinfo **result);

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_RESOLV_DNS_PROXY_H
