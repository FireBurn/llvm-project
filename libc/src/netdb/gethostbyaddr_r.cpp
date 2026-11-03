//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of gethostbyaddr_r
///
//===----------------------------------------------------------------------===//

#include "src/netdb/gethostbyaddr_r.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/socklen_t.h"
#include "hdr/types/struct_hostent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/hostent_storage.h"
#include "src/netdb/hosts_storage.h"
#include "src/netdb/reentrant.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, gethostbyaddr_r,
                   (const void *addr, socklen_t len, int type,
                    struct hostent *result_buf, char *buf, size_t buflen,
                    struct hostent **result, int *h_errnop)) {
  if (result == nullptr)
    return EINVAL;
  *result = nullptr;
  if (result_buf == nullptr || buf == nullptr)
    return EINVAL;

  // A storage of its own, so that what an earlier call of the function without
  // _r returned stays as it is.
  netdb::HostentStorage storage;
  int error = 0;
  struct hostent *found =
      netdb::fill_hostent_by_address(addr, len, type, storage, error);
  return netdb::return_entry(found, result_buf, buf, buflen, result, error,
                             h_errnop);
}

} // namespace LIBC_NAMESPACE_DECL
