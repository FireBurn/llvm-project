//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of setstate_r.
///
//===----------------------------------------------------------------------===//

#include "src/stdlib/setstate_r.h"

#include "hdr/errno_macros.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdlib/random_r_util.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, setstate_r,
                   (char *__restrict state,
                    struct random_data *__restrict buf)) {
  if (state == nullptr || buf == nullptr) {
    libc_errno = EINVAL;
    return -1;
  }

  // What the old table was doing is recorded in it before it is let go, so a
  // later setstate_r can take it up again.
  random_internal::State old;
  if (random_internal::load(buf, old))
    random_internal::save(old);

  random_internal::State s;
  if (!random_internal::adopt(s, reinterpret_cast<int32_t *>(state))) {
    // The word in front of the table is not one this wrote.
    libc_errno = EINVAL;
    return -1;
  }
  random_internal::store(buf, s);
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
