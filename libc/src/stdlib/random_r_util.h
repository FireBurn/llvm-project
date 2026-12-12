//===-- The generator of random_r and its relatives -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The reentrant functions run the generator random uses, over a table the
/// caller holds. Their state is a struct random_data, which keeps where the
/// generator is as pointers into the table, where random_util.h keeps it as
/// positions, so this turns one into the other and back.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDLIB_RANDOM_R_UTIL_H
#define LLVM_LIBC_SRC_STDLIB_RANDOM_R_UTIL_H

#include "hdr/stdint_proxy.h"
#include "hdr/types/struct_random_data.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/stdlib/random_util.h"

namespace LIBC_NAMESPACE_DECL {
namespace random_internal {

// Reads the generator out of what the caller holds. It is false when the
// structure was never set up by initstate_r, or holds a kind there is none of.
LIBC_INLINE bool load(const struct random_data *buf, State &s) {
  if (buf->state == nullptr || buf->rand_type < 0 ||
      buf->rand_type >= KIND_COUNT)
    return false;
  configure(s, buf->rand_type);
  s.table = buf->state;
  s.front = 0;
  s.rear = 0;
  if (s.kind != 0) {
    s.front = static_cast<int>(buf->fptr - buf->state);
    s.rear = static_cast<int>(buf->rptr - buf->state);
    if (s.front < 0 || s.front >= s.degree || s.rear < 0 || s.rear >= s.degree)
      return false;
  }
  return true;
}

LIBC_INLINE void store(struct random_data *buf, const State &s) {
  buf->rand_type = s.kind;
  buf->rand_deg = s.degree;
  buf->rand_sep = s.separation;
  buf->state = s.table;
  buf->end_ptr = s.table + s.degree;
  buf->fptr = s.table + s.front;
  buf->rptr = s.table + s.rear;
}

} // namespace random_internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDLIB_RANDOM_R_UTIL_H
