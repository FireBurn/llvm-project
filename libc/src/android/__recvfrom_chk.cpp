//===-- Implementation of __recvfrom_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __recvfrom_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__recvfrom_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/sys/socket/recvfrom.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, __recvfrom_chk,
                   (int fd, void *buf, size_t len, size_t buf_len, int flags,
                    struct sockaddr *addr, socklen_t *addrlen)) {
  fortify::check_access("recvfrom: prevented write past end of buffer", len,
                        buf_len);
  return LIBC_NAMESPACE::recvfrom(fd, buf, len, flags, addr, addrlen);
}

} // namespace LIBC_NAMESPACE_DECL
