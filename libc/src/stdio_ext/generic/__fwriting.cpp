//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __fwriting
///
//===----------------------------------------------------------------------===//

#include "src/stdio_ext/__fwriting.h"

#include "hdr/types/FILE.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// Whether the stream is only for writing, or the last operation on it was a
// write.
LLVM_LIBC_FUNCTION(int, __fwriting, (::FILE * raw_stream)) {
  if (raw_stream == nullptr)
    return 0;
  auto *stream = reinterpret_cast<LIBC_NAMESPACE::File *>(raw_stream);
  return !stream->is_readable() || stream->last_op_was_write();
}

} // namespace LIBC_NAMESPACE_DECL
