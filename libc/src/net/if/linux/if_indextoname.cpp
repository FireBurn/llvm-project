//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of if_indextoname.
///
//===----------------------------------------------------------------------===//

#include "src/net/if/if_indextoname.h"

#include "hdr/types/struct_ifreq.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/net/if/linux/if_indextoname_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, if_indextoname,
                   (unsigned int ifindex, char *ifname)) {
  auto result = internal::if_indextoname_impl(ifindex, ifname);
  if (!result) {
    libc_errno = result.error();
    return nullptr;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
