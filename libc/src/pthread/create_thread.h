//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Creation of a thread from its attributes
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_PTHREAD_CREATE_THREAD_H
#define LLVM_LIBC_SRC_PTHREAD_CREATE_THREAD_H

#include "hdr/types/pthread_attr_t.h"
#include "hdr/types/pthread_t.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/thread.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Starts a thread, with the default attributes where attr is null. Returns 0 or
// an error number.
int create_thread(pthread_t *th, const pthread_attr_t *attr,
                  ThreadRunnerPosix *func, void *arg);

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_PTHREAD_CREATE_THREAD_H
