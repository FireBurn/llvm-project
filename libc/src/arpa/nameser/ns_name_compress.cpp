//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of ns_name_compress
///
//===----------------------------------------------------------------------===//

#include "src/arpa/nameser/ns_name_compress.h"
#include "hdr/errno_macros.h"
#include "src/__support/CPP/algorithm.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/arpa/nameser/ns_name_codec.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, ns_name_compress,
                   (const char *src, unsigned char *dst, size_t dstsiz,
                    const unsigned char **dnptrs,
                    const unsigned char **lastdnptr)) {
  unsigned char wire[nameser::MAX_WIRE_NAME + 1];
  if (src == nullptr || dst == nullptr) {
    libc_errno = EMSGSIZE;
    return -1;
  }
  auto result = nameser::pton(src, wire, sizeof(wire));
  // No name takes more than this.
  const size_t room = cpp::min(dstsiz, sizeof(wire));
  if (result)
    result =
        nameser::pack(wire, dst, static_cast<int>(room), dnptrs, lastdnptr);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return *result;
}

} // namespace LIBC_NAMESPACE_DECL
