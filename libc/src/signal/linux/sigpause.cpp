//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sigpause.
///
//===----------------------------------------------------------------------===//

#include "src/signal/sigpause.h"

#include "hdr/errno_macros.h"
#include "hdr/types/sigset_t.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/rt_sigsuspend.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/cancel.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sigpause, (int signum)) {
  // Waits with the caller's mask, less the one signal named.
  sigset_t set;
  auto result = signals::get_mask(set);
  if (result && !signals::remove(set, signum))
    result = Error(EINVAL);
  if (result)
    result = internal::cancellable(
        [&] { return linux_syscalls::rt_sigsuspend(&set); });
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
