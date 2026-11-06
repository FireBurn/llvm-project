//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of pthread_rwlock_timedrdlock_monotonic_np.
///
//===----------------------------------------------------------------------===//

#include "src/pthread/pthread_rwlock_timedrdlock_monotonic_np.h"

#include "hdr/types/struct_timespec.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/pthread/rwlock_timed.h"

#include <pthread.h>

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, pthread_rwlock_timedrdlock_monotonic_np,
                   (pthread_rwlock_t *__restrict rwlock,
                    const struct timespec *__restrict abstime)) {
  return internal::rwlock_timed_lock(rwlock, abstime, /*is_realtime=*/false,
                                     /*is_write=*/false);
}

} // namespace LIBC_NAMESPACE_DECL
