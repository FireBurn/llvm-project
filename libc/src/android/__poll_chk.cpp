//===----------------------------------------------------------------------===//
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
#include "src/__support/OSUtil/linux/syscall_wrappers/poll.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/cancel.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __poll_chk,
                   (struct pollfd * fds, nfds_t count, int timeout,
                    size_t fds_len)) {
  if (fds_len / sizeof(*fds) < count)
    fortify::fail("poll: pollfd array is smaller than the count");
  auto result = internal::cancellable(
      [&] { return linux_syscalls::poll(fds, count, timeout); });
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
