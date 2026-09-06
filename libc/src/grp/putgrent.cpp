//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of putgrent
///
//===----------------------------------------------------------------------===//

#include "src/grp/putgrent.h"

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_group.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdio/generic/stream_printf.h"

namespace LIBC_NAMESPACE_DECL {

static ErrorOr<int> write_entry(const struct group *g, ::FILE *stream) {
  const char *password = g->gr_passwd != nullptr ? g->gr_passwd : "";
  // A name opening with a plus or a minus is one of the lines that used to
  // pull entries in from the network database. Those carry no number of their
  // own, so writing the zero it was read as back out would turn the line into
  // something it was not.
  const bool from_network_database =
      g->gr_name[0] == '+' || g->gr_name[0] == '-';
  auto written =
      from_network_database
          ? internal::stream_printf(stream, "%s:%s::", g->gr_name, password)
          : internal::stream_printf(stream, "%s:%s:%u:", g->gr_name, password,
                                    static_cast<unsigned>(g->gr_gid));
  for (size_t i = 0; written && g->gr_mem != nullptr && g->gr_mem[i] != nullptr;
       ++i)
    written =
        internal::stream_printf(stream, i == 0 ? "%s" : ",%s", g->gr_mem[i]);
  if (!written)
    return written;
  return internal::stream_printf(stream, "\n");
}

// Writes one entry in the form the group file holds it. The member list is
// comma separated, and a group with none has an empty last field.
LLVM_LIBC_FUNCTION(int, putgrent, (const struct group *g, ::FILE *stream)) {
  if (g == nullptr || stream == nullptr || g->gr_name == nullptr) {
    libc_errno = EINVAL;
    return -1;
  }
  // Held so that another thread's output cannot come between the fields.
  File::FileLock lock(reinterpret_cast<File *>(stream));
  auto written = write_entry(g, stream);
  if (!written) {
    libc_errno = written.error();
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
