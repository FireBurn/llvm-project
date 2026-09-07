//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// One exchange with a name server
///
//===----------------------------------------------------------------------===//

#include "src/netdb/resolv/exchange.h"

#include "hdr/types/size_t.h"
#include "src/__support/macros/config.h"
#include "src/netdb/resolv/ask_server.h"

namespace LIBC_NAMESPACE_DECL {
namespace resolv {

int exchange(const ResolvConf &conf, const unsigned char *message,
             size_t length, unsigned char *answer, size_t capacity) {
  if (message == nullptr || answer == nullptr || length == 0)
    return -1;

  for (size_t attempt = 0; attempt < conf.attempts; ++attempt) {
    for (size_t i = 0; i < conf.server_count; ++i) {
      const size_t received = ask_server(conf.servers[i], conf.timeout_seconds,
                                         message, length, answer, capacity);
      if (received != 0)
        return static_cast<int>(received);
    }
  }
  return -1;
}

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL
