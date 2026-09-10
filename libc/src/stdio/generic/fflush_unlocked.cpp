//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fflush_unlocked
///
//===----------------------------------------------------------------------===//

#include "src/stdio/fflush_unlocked.h"
#include "src/__support/File/file.h"

#include "hdr/stdio_macros.h"
#include "hdr/types/FILE.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdio/fflush_internal.h"

namespace LIBC_NAMESPACE_DECL {

// The caller holds the lock of the stream it gives. For every open stream, as
// a null pointer asks, the lock of each is taken as fflush does.
LLVM_LIBC_FUNCTION(int, fflush_unlocked, (::FILE * stream)) {
  if (stream == nullptr) {
    ErrorOr<int> all = internal::flush_all_streams();
    if (all)
      return *all;
    libc_errno = all.error();
    return EOF;
  }
  int result =
      reinterpret_cast<LIBC_NAMESPACE::File *>(stream)->flush_unlocked();
  if (result != 0) {
    libc_errno = result;
    return EOF;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
