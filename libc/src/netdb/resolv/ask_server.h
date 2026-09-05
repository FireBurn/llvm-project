//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Sending a question to one name server and waiting for its answer.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NETDB_RESOLV_ASK_SERVER_H
#define LLVM_LIBC_SRC_NETDB_RESOLV_ASK_SERVER_H

#include "hdr/types/size_t.h"
#include "src/__support/macros/config.h"
#include "src/netdb/resolv/resolv_conf.h"

namespace LIBC_NAMESPACE_DECL {
namespace resolv {

// Sends |message| to |server| and copies its reply into |answer|. Returns how
// long the reply is, or zero where none came within |timeout_seconds|.
size_t ask_server(const Nameserver &server, size_t timeout_seconds,
                  const unsigned char *message, size_t length,
                  unsigned char *answer, size_t capacity);

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NETDB_RESOLV_ASK_SERVER_H
