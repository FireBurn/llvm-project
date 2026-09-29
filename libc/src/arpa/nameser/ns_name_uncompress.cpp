//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of ns_name_uncompress
///
//===----------------------------------------------------------------------===//

#include "src/arpa/nameser/ns_name_uncompress.h"

#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/arpa/nameser/ns_name_uncompress_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, ns_name_uncompress,
                   (const unsigned char *msg, const unsigned char *eom,
                    const unsigned char *src, char *dst, size_t dstsiz)) {
  auto result = internal::ns_name_uncompress_impl(msg, eom, src, dst, dstsiz);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
