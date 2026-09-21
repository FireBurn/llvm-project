//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __libc_current_sigrtmin
///
//===----------------------------------------------------------------------===//

#include "src/compat/__libc_current_sigrtmin.h"

#include "hdr/signal_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// SIGRTMIN is a call to this in other C libraries, so programs built against
// them need the symbol.
LLVM_LIBC_FUNCTION(int, __libc_current_sigrtmin, (void)) { return SIGRTMIN; }

} // namespace LIBC_NAMESPACE_DECL
