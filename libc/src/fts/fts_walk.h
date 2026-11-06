//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The walk of a directory tree behind fts
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_FTS_FTS_WALK_H
#define LLVM_LIBC_SRC_FTS_FTS_WALK_H

#include "hdr/types/FTS.h"
#include "hdr/types/FTSENT.h"
#include "hdr/types/__fts_compare_func_t.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace fts_internal {

ErrorOr<FTS *> open_walk(char *const *paths, int options,
                         __fts_compare_func_t compare);

// Returns null at the end of the walk. What goes wrong on the way is in the
// entry it happened to.
FTSENT *read_next(FTS *fts);

ErrorOr<FTSENT *> children_of(FTS *fts, int options);

void close_walk(FTS *fts);

} // namespace fts_internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_FTS_FTS_WALK_H
