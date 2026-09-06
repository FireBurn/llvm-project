//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fgetsgent_r
///
//===----------------------------------------------------------------------===//

#include "src/gshadow/fgetsgent_r.h"

#include "hdr/errno_macros.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/pwd/stream_entry.h"
#include "src/gshadow/gshadow_r_utils.h"
#include "src/gshadow/gshadow_utils.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, fgetsgent_r,
                   (::FILE * stream, struct sgrp *sgbuf, char *buf,
                    size_t buflen, struct sgrp **sgbufp)) {
  if (sgbufp != nullptr)
    *sgbufp = nullptr;
  if (stream == nullptr || sgbuf == nullptr || buf == nullptr ||
      sgbufp == nullptr)
    return EINVAL;

  gshadow_r::Split split;
  if (!gshadow_r::split_buffer(buf, buflen, &split))
    return ERANGE;

  auto *file = reinterpret_cast<File *>(stream);
  const auto position = file->tell();
  const ErrorOr<size_t> length = pwd::read_record(file, split.line);
  if (!length.has_value())
    return length.error();
  const auto parsed = gshadow::parse_line_into(
      split.line.first(*length + 1), sgbuf, split.admins, split.max_admins,
      split.members, split.max_members);
  if (!parsed.has_value()) {
    // As for a line that does not fit, the caller can try again with more room.
    if (parsed.error() == ERANGE && position.has_value())
      file->seek(position.value(), SEEK_SET);
    return parsed.error();
  }
  *sgbufp = sgbuf;
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
