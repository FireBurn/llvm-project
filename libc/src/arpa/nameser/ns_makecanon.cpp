//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of ns_makecanon
///
//===----------------------------------------------------------------------===//

#include "src/arpa/nameser/ns_makecanon.h"

#include "hdr/errno_macros.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/arpa/nameser/canonical_name.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, ns_makecanon,
                   (const char *src, char *dst, size_t dstsiz)) {
  if (!internal::canonical_name(src, dst, dstsiz)) {
    libc_errno = EMSGSIZE;
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
