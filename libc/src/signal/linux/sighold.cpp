//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sighold.
///
//===----------------------------------------------------------------------===//

#include "src/signal/sighold.h"

#include "hdr/errno_macros.h"
#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/linux/setxid_signal.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sighold, (int signum)) {
  sigset_t set = signals::empty_set();
  if (!signals::add(set, signum)) {
    libc_errno = EINVAL;
    return -1;
  }
  auto result = signals::block(set);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  internal::keep_setxid_unblocked(SIG_BLOCK, &set);
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
