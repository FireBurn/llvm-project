//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of putsgent
///
//===----------------------------------------------------------------------===//

#include "src/gshadow/putsgent.h"

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdio/generic/stream_printf.h"

namespace LIBC_NAMESPACE_DECL {

// Writes one comma separated list and what ends it. A null array and an empty
// one both come out as nothing, which is what the file holds for a group with
// no members.
static ErrorOr<int> write_list(::FILE *stream, char *const *names,
                               const char *end) {
  for (size_t i = 0; names != nullptr && names[i] != nullptr; ++i) {
    auto written =
        internal::stream_printf(stream, i == 0 ? "%s" : ",%s", names[i]);
    if (!written)
      return written;
  }
  return internal::stream_printf(stream, "%s", end);
}

LLVM_LIBC_FUNCTION(int, putsgent, (const struct sgrp *g, ::FILE *stream)) {
  if (g == nullptr || stream == nullptr || g->sg_namp == nullptr) {
    libc_errno = EINVAL;
    return -1;
  }

  // Held so that another thread's output cannot come between the fields.
  File::FileLock lock(reinterpret_cast<File *>(stream));
  auto written =
      internal::stream_printf(stream, "%s:%s:", g->sg_namp,
                              g->sg_passwd != nullptr ? g->sg_passwd : "");
  if (written)
    written = write_list(stream, g->sg_adm, ":");
  if (written)
    written = write_list(stream, g->sg_mem, "\n");
  if (!written) {
    libc_errno = written.error();
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
