//===-- Implementation of __ppoll_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __ppoll_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__ppoll_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/poll/ppoll.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __ppoll_chk,
                   (struct pollfd * fds, nfds_t count,
                    const struct timespec *timeout, const sigset_t *mask,
                    size_t fds_len)) {
  if (fds_len / sizeof(*fds) < count)
    fortify::fail("ppoll: pollfd array is smaller than the count");
  return LIBC_NAMESPACE::ppoll(fds, count, timeout, mask);
}

} // namespace LIBC_NAMESPACE_DECL
