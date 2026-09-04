//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of setmntent
///
//===----------------------------------------------------------------------===//

#include "src/mntent/setmntent.h"

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/size_t.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_length.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(::FILE *, setmntent,
                   (const char *filename, const char *mode)) {
  if (filename == nullptr || mode == nullptr) {
    libc_errno = EINVAL;
    return nullptr;
  }
  // The table is not for the programs this one runs, so close-on-exec is asked
  // for as well.
  char flags[8];
  const size_t length = internal::string_length(mode);
  if (length + 2 > sizeof(flags)) {
    libc_errno = EINVAL;
    return nullptr;
  }
  inline_memcpy(flags, mode, length);
  inline_memcpy(flags + length, "e", 2);
  auto result = LIBC_NAMESPACE::openfile(filename, flags);
  if (!result.has_value()) {
    libc_errno = result.error();
    return nullptr;
  }
  return reinterpret_cast<::FILE *>(result.value());
}

} // namespace LIBC_NAMESPACE_DECL
