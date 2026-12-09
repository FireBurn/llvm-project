//===-- Implementation of __poll_chk --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __poll_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__poll_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/poll/poll.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __poll_chk,
                   (struct pollfd * fds, nfds_t count, int timeout,
                    size_t fds_len)) {
  if (fds_len / sizeof(*fds) < count)
    fortify::fail("poll: pollfd array is smaller than the count");
  return LIBC_NAMESPACE::poll(fds, count, timeout);
}

} // namespace LIBC_NAMESPACE_DECL
