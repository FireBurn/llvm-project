//===-- At-fork callback helpers  -------------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_THREADS_FORK_CALLBACKS_H
#define LLVM_LIBC_SRC___SUPPORT_THREADS_FORK_CALLBACKS_H

#include "hdr/types/size_t.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

using ForkCallback = void(void);

// `dso` is a pointer into the object the handlers belong to, where the caller
// knows it.
bool register_atfork_callbacks(ForkCallback *prepare_cd,
                               ForkCallback *parent_cb, ForkCallback *child_cb,
                               const void *dso = nullptr);

// Drops the handlers whose code, or `dso`, is in [start, start + size), which
// is about to be unmapped.
void unregister_atfork_callbacks_in(const void *start, size_t size);
void invoke_prepare_callbacks();
void invoke_parent_callbacks();

// Gives back the lock invoke_prepare_callbacks took, where the fork it was
// taken for did not happen.
void release_atfork_lock();
void invoke_child_callbacks();

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_THREADS_FORK_CALLBACKS_H
