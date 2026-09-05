//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The walk of a directory tree behind ftw and nftw
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_FTW_FTW_WALK_H
#define LLVM_LIBC_SRC_FTW_FTW_WALK_H

#include "hdr/types/__ftw_func_t.h"
#include "hdr/types/__nftw_func_t.h"
#include "hdr/types/struct_FTW.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace ftw_internal {

// What the callback is, in whichever of the two shapes the caller asked for.
struct Callback {
  __ftw_func_t simple = nullptr;
  __nftw_func_t with_position = nullptr;

  LIBC_INLINE int operator()(const char *path, const struct stat *info,
                             int kind, struct FTW *position) const {
    if (with_position != nullptr)
      return with_position(path, info, kind, position);
    return simple(path, info, kind);
  }
};

// Walks the tree below root. Returns what the callback returned to end the
// walk, or 0.
ErrorOr<int> walk_tree(const char *root, Callback callback, int descriptors,
                       int flags);

} // namespace ftw_internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_FTW_FTW_WALK_H
