//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of initstate_r.
///
//===----------------------------------------------------------------------===//

#include "src/stdlib/initstate_r.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdlib/random_r_util.h"

namespace LIBC_NAMESPACE_DECL {

// The size of the table decides how long the sequence runs before it
// repeats, as it does for initstate.
LLVM_LIBC_FUNCTION(int, initstate_r,
                   (unsigned int seed, char *__restrict state, size_t size,
                    struct random_data *__restrict buf)) {
  if (buf == nullptr || state == nullptr ||
      size < random_internal::KIND_BYTES[0]) {
    libc_errno = EINVAL;
    return -1;
  }

  random_internal::State s;
  random_internal::configure(s, random_internal::kind_for_size(size));
  s.table = reinterpret_cast<int32_t *>(state) + 1;
  s.front = 0;
  s.rear = 0;
  random_internal::seed(s, seed);
  random_internal::save(s);
  random_internal::store(buf, s);
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
