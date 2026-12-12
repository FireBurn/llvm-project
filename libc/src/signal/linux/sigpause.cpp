//===-- Implementation of sigpause -----------------------------------------
//===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/signal/sigpause.h"

#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/signal/sigdelset.h"
#include "src/signal/sigprocmask.h"
#include "src/signal/sigsuspend.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sigpause, (int signum)) {
  // Waits with the caller's mask, less the one signal named.
  sigset_t set;
  if (LIBC_NAMESPACE::sigprocmask(SIG_BLOCK, nullptr, &set) != 0 ||
      LIBC_NAMESPACE::sigdelset(&set, signum) != 0)
    return -1;
  return LIBC_NAMESPACE::sigsuspend(&set);
}

} // namespace LIBC_NAMESPACE_DECL
