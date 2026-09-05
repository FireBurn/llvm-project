//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of if_nametoindex.
///
//===----------------------------------------------------------------------===//

#include "src/net/if/if_nametoindex.h"

#include "hdr/types/struct_ifreq.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/net/if/linux/if_nametoindex_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(unsigned int, if_nametoindex, (const char *ifname)) {
  auto result = internal::if_nametoindex_impl(ifname);
  if (!result) {
    libc_errno = result.error();
    return 0;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
