//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fgetgrent
///
//===----------------------------------------------------------------------===//

#include "src/grp/fgetgrent.h"

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/struct_group.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/pwd/stream_entry.h"
#include "src/grp/grp_utils.h"

namespace LIBC_NAMESPACE_DECL {

// The entry the last call returned, which the next one overwrites.
static struct group entry;
static LIBC_CONSTINIT DynamicBuffer buffer;

// Reads one entry from a stream the caller opened, rather than from the
// group file. Blank lines and comments are passed over.
LLVM_LIBC_FUNCTION(struct group *, fgetgrent, (::FILE * stream)) {
  if (stream == nullptr) {
    libc_errno = EINVAL;
    return nullptr;
  }

  const ErrorOr<int> result =
      pwd::read_entry(reinterpret_cast<File *>(stream), &entry, buffer);
  if (!result.has_value()) {
    // The end of the file is not an error to report.
    if (result.error() != ENOENT)
      libc_errno = result.error();
    return nullptr;
  }
  return &entry;
}

} // namespace LIBC_NAMESPACE_DECL
