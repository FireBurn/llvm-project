//===-- Linux implementation of sigfillset --------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/signal/sigfillset.h"

#include "hdr/types/sigset_t.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/cancel.h"
#include "src/__support/threads/linux/setxid_signal.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sigfillset, (sigset_t * set)) {
  if (!set) {
    libc_errno = EINVAL;
    return -1;
  }
  *set = signals::full_set();
  // These belong to the library, and have to reach a thread whatever it blocks
  // or waits for.
  signals::remove(*set, internal::CANCEL_SIGNAL);
  signals::remove(*set, internal::SETXID_SIGNAL);
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
