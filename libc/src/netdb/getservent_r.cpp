//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getservent_r
///
//===----------------------------------------------------------------------===//

#include "src/netdb/getservent_r.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_servent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/reentrant.h"
#include "src/netdb/serv_storage.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, getservent_r,
                   (struct servent * result_buf, char *buf, size_t buflen,
                    struct servent **result)) {
  if (result == nullptr)
    return EINVAL;
  *result = nullptr;
  if (result_buf == nullptr || buf == nullptr)
    return EINVAL;

  auto &storage = internal::serv_storage();
  const int status =
      netdb::return_entry(storage.next(), result_buf, buf, buflen, result);
  // The caller asks for this entry again, with a larger buffer.
  if (status == ERANGE)
    storage.put_back();
  return status;
}

} // namespace LIBC_NAMESPACE_DECL
