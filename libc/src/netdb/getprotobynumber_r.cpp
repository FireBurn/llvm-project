//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getprotobynumber_r
///
//===----------------------------------------------------------------------===//

#include "src/netdb/getprotobynumber_r.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_protoent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/reentrant.h"
#include "src/netdb/resolv/protocols.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, getprotobynumber_r,
                   (int number, struct protoent *result_buf, char *buf,
                    size_t buflen, struct protoent **result)) {
  if (result == nullptr)
    return EINVAL;
  *result = nullptr;
  if (result_buf == nullptr || buf == nullptr)
    return EINVAL;

  resolv::ProtoStorage storage;
  return netdb::return_entry(resolv::by_number(number, storage), result_buf,
                             buf, buflen, result);
}

} // namespace LIBC_NAMESPACE_DECL
