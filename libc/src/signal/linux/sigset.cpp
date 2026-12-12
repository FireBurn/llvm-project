//===-- Implementation of sigset -------------------------------------------
//===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/signal/sigset.h"

#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "hdr/types/struct_sigaction.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/signal/sigaction.h"
#include "src/signal/sigaddset.h"
#include "src/signal/sigemptyset.h"
#include "src/signal/sigismember.h"
#include "src/signal/sigprocmask.h"

namespace LIBC_NAMESPACE_DECL {

// LLVM_LIBC_FUNCTION cannot take a function pointer written out as a return
// type.
using signal_handler = void (*)(int);

LLVM_LIBC_FUNCTION(signal_handler, sigset,
                   (int signum, signal_handler handler)) {
  sigset_t set;
  sigset_t old_mask;
  if (LIBC_NAMESPACE::sigemptyset(&set) != 0 ||
      LIBC_NAMESPACE::sigaddset(&set, signum) != 0)
    return SIG_ERR;

  // SIG_HOLD blocks the signal and leaves its disposition alone. Anything else
  // is the new disposition, and unblocks the signal.
  struct sigaction action{};
  struct sigaction old_action{};
  const bool hold = handler == SIG_HOLD;
  if (!hold)
    action.sa_handler = handler;
  if (LIBC_NAMESPACE::sigaction(signum, hold ? nullptr : &action,
                                &old_action) != 0)
    return SIG_ERR;
  if (LIBC_NAMESPACE::sigprocmask(hold ? SIG_BLOCK : SIG_UNBLOCK, &set,
                                  &old_mask) != 0)
    return SIG_ERR;

  return LIBC_NAMESPACE::sigismember(&old_mask, signum) == 1
             ? SIG_HOLD
             : old_action.sa_handler;
}

} // namespace LIBC_NAMESPACE_DECL
