//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Where a context goes when the function makecontext gave it returns.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_UCONTEXT_RESUME_CONTEXT_H
#define LLVM_LIBC_SRC_UCONTEXT_RESUME_CONTEXT_H

#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/stdlib/exit.h"
#include "src/ucontext/setcontext.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Each architecture calls this from the assembly that the function returns to.
[[noreturn]] LIBC_INLINE void resume_context(ucontext_t *link) {
  if (link != nullptr)
    LIBC_NAMESPACE::setcontext(link);
  // Either there was nowhere to go, or the switch itself failed. Neither
  // leaves anything to return to, so the process ends, as it does with glibc.
  LIBC_NAMESPACE::exit(link == nullptr ? 0 : -1);
  __builtin_unreachable();
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_UCONTEXT_RESUME_CONTEXT_H
