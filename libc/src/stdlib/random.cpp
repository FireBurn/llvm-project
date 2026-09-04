//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of random
///
//===----------------------------------------------------------------------===//

#include "src/stdlib/random.h"

#include "src/__support/CPP/mutex.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/stdlib/random_util.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(long, random, (void)) {
  cpp::lock_guard guard(random_internal::lock);
  random_internal::ensure_seeded();
  return static_cast<long>(random_internal::next(random_internal::state));
}

} // namespace LIBC_NAMESPACE_DECL
