//===-- Implementation of __register_atfork
//-----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __register_atfork, which is what pthread_atfork becomes
/// in programs built against bionic or glibc. It also names the object the
/// handlers belong to.
///
//===----------------------------------------------------------------------===//

#include "src/pthread/__register_atfork.h"

#include "hdr/errno_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/fork_callbacks.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __register_atfork,
                   (__atfork_callback_t prepare, __atfork_callback_t parent,
                    __atfork_callback_t child, void *dso)) {
  return register_atfork_callbacks(prepare, parent, child, dso) ? 0 : ENOMEM;
}

} // namespace LIBC_NAMESPACE_DECL
