//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The function behind bionic's CMSG_NXTHDR.
///
//===----------------------------------------------------------------------===//

#include "src/android/__cmsg_nxthdr.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_cmsghdr.h"
#include "hdr/types/struct_msghdr.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(struct cmsghdr *, __cmsg_nxthdr,
                   (struct msghdr * msg, struct cmsghdr *cmsg)) {
  // Control messages are padded to the alignment of a long.
  const size_t step = (cmsg->cmsg_len + sizeof(long) - 1) & ~(sizeof(long) - 1);
  auto *next =
      reinterpret_cast<struct cmsghdr *>(reinterpret_cast<char *>(cmsg) + step);
  const size_t used =
      static_cast<size_t>(reinterpret_cast<char *>(next + 1) -
                          static_cast<char *>(msg->msg_control));
  return used > msg->msg_controllen ? nullptr : next;
}

} // namespace LIBC_NAMESPACE_DECL
