//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of readdir_r
///
//===----------------------------------------------------------------------===//

#include "readdir_r.h"

#include "src/__support/File/dir.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

#include <dirent.h>

namespace LIBC_NAMESPACE_DECL {

// The entry is copied into the caller's, so that a thread other than the one
// that holds the directory can keep it, which is what the function is for.
// A caller's entry is as large as the largest the library returns.
LLVM_LIBC_FUNCTION(int, readdir_r,
                   (::DIR * dir, struct ::dirent *entry,
                    struct ::dirent **result)) {
  const ErrorOr<bool> found = reinterpret_cast<Dir *>(dir)->read_into(entry);
  *result = found && *found ? entry : nullptr;
  return found ? 0 : found.error();
}

} // namespace LIBC_NAMESPACE_DECL
