//===-- Implementation of __sendto_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __sendto_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__sendto_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/sys/socket/sendto.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, __sendto_chk,
                   (int fd, const void *buf, size_t len, size_t buf_len,
                    int flags, const struct sockaddr *addr,
                    socklen_t addrlen)) {
  fortify::check_access("sendto: prevented read past end of buffer", len,
                        buf_len);
  return LIBC_NAMESPACE::sendto(fd, buf, len, flags, addr, addrlen);
}

} // namespace LIBC_NAMESPACE_DECL
