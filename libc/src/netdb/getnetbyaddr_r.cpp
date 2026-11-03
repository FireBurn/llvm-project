//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getnetbyaddr_r
///
//===----------------------------------------------------------------------===//

#include "src/netdb/getnetbyaddr_r.h"

#include "hdr/errno_macros.h"
#include "hdr/netdb_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_netent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/reentrant.h"
#include "src/netdb/resolv/networks.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, getnetbyaddr_r,
                   (uint32_t net, int type, struct netent *result_buf,
                    char *buf, size_t buflen, struct netent **result,
                    int *h_errnop)) {
  if (result == nullptr)
    return EINVAL;
  *result = nullptr;
  if (result_buf == nullptr || buf == nullptr)
    return EINVAL;

  resolv::NetStorage storage;
  return netdb::return_entry(resolv::net_by_addr(net, type, storage),
                             result_buf, buf, buflen, result, HOST_NOT_FOUND,
                             h_errnop);
}

} // namespace LIBC_NAMESPACE_DECL
