//===-- Implementation of sigignore ----------------------------------------
//===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/signal/sigignore.h"

#include "hdr/signal_macros.h"
#include "hdr/types/struct_sigaction.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/signal/sigaction.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sigignore, (int signum)) {
  struct sigaction action{};
  action.sa_handler = SIG_IGN;
  return LIBC_NAMESPACE::sigaction(signum, &action, nullptr);
}

} // namespace LIBC_NAMESPACE_DECL
