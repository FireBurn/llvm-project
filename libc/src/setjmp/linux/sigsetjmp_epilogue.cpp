//===-- Implementation of sigsetjmp_epilogue ------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/setjmp/sigsetjmp_epilogue.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/common.h"

namespace LIBC_NAMESPACE_DECL {
[[gnu::returns_twice]] int sigsetjmp_epilogue(sigjmp_buf buffer, int retval) {
  // The public type may be a plain array, as bionic's is.
  __jmp_buf *state = reinterpret_cast<__jmp_buf *>(buffer);
  if (retval)
    signals::set_mask(state->sigmask);
  else
    signals::get_mask(state->sigmask);
  return retval;
}
} // namespace LIBC_NAMESPACE_DECL
