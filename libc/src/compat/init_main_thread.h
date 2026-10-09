//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The description of the first thread
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_COMPAT_INIT_MAIN_THREAD_H
#define LLVM_LIBC_SRC_COMPAT_INIT_MAIN_THREAD_H

#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// The startup code describes the thread it was entered on before anything
// asks about it, and a program that did not start through it has nobody to
// do that. Until it is done the attributes in the TCB are null, and
// pthread_self, pthread_equal and everything reached through pthread_once fault
// on it. The loader calls this too, since the initialisers it runs come before
// the startup code.
//
// Calling this more than once is harmless: the second call sees the work
// already done and leaves it alone.
int init_main_thread();

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_COMPAT_INIT_MAIN_THREAD_H
