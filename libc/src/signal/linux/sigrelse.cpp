//===-- Implementation of sigrelse -----------------------------------------
//===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/signal/sigrelse.h"

#include "hdr/signal_macros.h"
#include "hdr/types/sigset_t.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/signal/sigaddset.h"
#include "src/signal/sigemptyset.h"
#include "src/signal/sigprocmask.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sigrelse, (int signum)) {
  sigset_t set;
  if (LIBC_NAMESPACE::sigemptyset(&set) != 0 ||
      LIBC_NAMESPACE::sigaddset(&set, signum) != 0)
    return -1;
  return LIBC_NAMESPACE::sigprocmask(SIG_UNBLOCK, &set, nullptr);
}

} // namespace LIBC_NAMESPACE_DECL
