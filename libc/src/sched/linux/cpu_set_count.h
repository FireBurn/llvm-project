//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Counting of the processors in a set
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_SCHED_LINUX_CPU_SET_COUNT_H
#define LLVM_LIBC_SRC_SCHED_LINUX_CPU_SET_COUNT_H

#include "hdr/types/cpu_set_t.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/bit.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

LIBC_INLINE int cpu_set_count(size_t cpuset_size, const cpu_set_t *mask) {
  int result = 0;
  for (size_t i = 0; i < cpuset_size / sizeof(long); ++i)
    result += cpp::popcount(mask->__bits[i]);
  return result;
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_SCHED_LINUX_CPU_SET_COUNT_H
