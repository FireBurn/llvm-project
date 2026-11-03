//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of get_nprocs that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/sys/sysinfo/linux/get_nprocs_impl.h"

#include "hdr/types/cpu_set_t.h"
#include "src/__support/CPP/span.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sched_getaffinity.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/sched/linux/cpu_set_count.h"

namespace LIBC_NAMESPACE_DECL {

namespace internal {

// How many processors this process may actually run on, which is what
// callers sizing a thread pool want. An affinity mask narrower than the
// machine is the answer, not a reason to ignore it.
int get_nprocs_impl() {
  // The kernel writes only as much as its own mask holds.
  cpu_set_t mask = {};
  if (!linux_syscalls::sched_getaffinity(
          0, cpp::span<unsigned char>(reinterpret_cast<unsigned char *>(&mask),
                                      sizeof(mask))))
    return 1;
  int count = internal::cpu_set_count(sizeof(mask), &mask);
  return count > 0 ? count : 1;
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
