//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Read-write lock waits that have a limit
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_PTHREAD_RWLOCK_TIMED_H
#define LLVM_LIBC_SRC_PTHREAD_RWLOCK_TIMED_H

#include "hdr/errno_macros.h"
#include "hdr/types/struct_timespec.h"
#include "src/__support/libc_assert.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/optimization.h"
#include "src/__support/threads/unix_rwlock.h"
#include "src/__support/time/abs_timeout.h"

#include <pthread.h>

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Takes the lock to read or to write, waiting until abstime at most. Returns 0
// or an error number.
LIBC_INLINE int rwlock_timed_lock(pthread_rwlock_t *rwlock,
                                  const struct timespec *abstime,
                                  bool is_realtime, bool is_write) {
  if (!rwlock)
    return EINVAL;
  RwLock *rw = reinterpret_cast<RwLock *>(rwlock);
  LIBC_ASSERT(abstime && "timed lock called with a null timeout");
  auto timeout = AbsTimeout::from_timespec(*abstime, is_realtime);
  if (LIBC_LIKELY(timeout.has_value()))
    return static_cast<int>(is_write ? rw->write_lock(timeout.value())
                                     : rw->read_lock(timeout.value()));

  switch (timeout.error()) {
  case AbsTimeout::Error::Invalid:
    return EINVAL;
  case AbsTimeout::Error::BeforeEpoch:
    return ETIMEDOUT;
  }
  __builtin_unreachable();
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_PTHREAD_RWLOCK_TIMED_H
