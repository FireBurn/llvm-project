//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Runs a function on every thread of the process, and changes credentials.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_THREADS_LINUX_SETXID_H
#define LLVM_LIBC_SRC___SUPPORT_THREADS_LINUX_SETXID_H

#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/linux/setxid_signal.h"
#include "src/__support/threads/raw_mutex.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Held while a thread is created. A thread created during a broadcast would
// copy its credentials from its creator, who may already have changed while
// the new thread was not yet there to be asked.
extern RawMutex thread_creation_lock;

// Gives back, in the child of a fork, the stacks of the detached threads that
// were still exiting in the parent.
void free_threads_after_fork();

// What a thread is asked to run, called with the arguments that were given for
// it. It runs in a signal handler, so it is a system call wrapper or as simple
// as one.
using ThreadFn = ErrorOr<int> (*)(long, long, long);

// Calls |fn| in every thread. The calling thread goes first and its result is
// returned. Should another thread then fail where the caller succeeded, the
// process is left with threads that differ, which is not safe to continue with
// where they differ in their credentials, so it aborts.
ErrorOr<int> run_on_every_thread(ThreadFn fn, long arg0, long arg1 = 0,
                                 long arg2 = 0);

// POSIX has the set*id calls change the credentials of the process, but Linux
// keeps them per thread, so |fn| is called in every thread. On Android only the
// calling thread is changed, as in bionic.
ErrorOr<int> setxid(ThreadFn fn, long arg0, long arg1 = 0, long arg2 = 0);

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_THREADS_LINUX_SETXID_H
