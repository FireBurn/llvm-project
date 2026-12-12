//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sigset.
///
//===----------------------------------------------------------------------===//

#include "src/signal/sigset.h"

#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "hdr/types/struct_sigaction.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/signal/linux/signal_utils.h"

namespace LIBC_NAMESPACE_DECL {

using signal_handler = void (*)(int);

LLVM_LIBC_FUNCTION(signal_handler, sigset,
                   (int signum, signal_handler handler)) {
  // SIG_HOLD blocks the signal and leaves its disposition alone. Anything else
  // is the new disposition, and unblocks the signal.
  const bool hold = handler == SIG_HOLD;
  struct sigaction action{};
  if (!hold)
    action.sa_handler = handler;
  struct sigaction old_action{};
  auto result =
      checked_sigaction(signum, hold ? nullptr : &action, &old_action);
  sigset_t old_mask = signals::empty_set();
  if (result)
    result = hold ? signals::block(signum, &old_mask)
                  : signals::unblock(signum, &old_mask);
  if (!result) {
    libc_errno = result.error();
    return SIG_ERR;
  }

  auto was_blocked = signals::is_member(old_mask, signum);
  return was_blocked && was_blocked.value() ? SIG_HOLD : old_action.sa_handler;
}

} // namespace LIBC_NAMESPACE_DECL
