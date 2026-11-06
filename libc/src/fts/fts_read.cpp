//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fts_read.
///
//===----------------------------------------------------------------------===//

#include "src/fts/fts_read.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/fts/fts_walk.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(FTSENT *, fts_read, (FTS * fts)) {
  FTSENT *entry = fts_internal::read_next(fts);
  // Null with errno 0 is the end of the walk.
  if (entry == nullptr)
    libc_errno = 0;
  return entry;
}

} // namespace LIBC_NAMESPACE_DECL
