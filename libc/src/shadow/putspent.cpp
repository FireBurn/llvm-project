//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of putspent
///
//===----------------------------------------------------------------------===//

#include "src/shadow/putspent.h"

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/struct_spwd.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdio/generic/stream_printf.h"

namespace LIBC_NAMESPACE_DECL {

static ErrorOr<int> write_entry(const struct spwd *p, ::FILE *stream) {
  auto written = internal::stream_printf(
      stream, "%s:%s:", p->sp_namp, p->sp_pwdp != nullptr ? p->sp_pwdp : "");
  // A day count of -1 means the file leaves that field empty.
  const long counts[] = {p->sp_lstchg, p->sp_min,   p->sp_max,
                         p->sp_warn,   p->sp_inact, p->sp_expire};
  for (long count : counts) {
    if (!written)
      return written;
    written = count < 0 ? internal::stream_printf(stream, ":")
                        : internal::stream_printf(stream, "%ld:", count);
  }
  if (!written)
    return written;

  // The last field carries no separator after it, and an unset flag is
  // written as nothing rather than as a number.
  if (p->sp_flag == static_cast<unsigned long>(-1))
    return internal::stream_printf(stream, "\n");
  return internal::stream_printf(stream, "%lu\n", p->sp_flag);
}

LLVM_LIBC_FUNCTION(int, putspent, (const struct spwd *p, ::FILE *stream)) {
  if (p == nullptr || stream == nullptr || p->sp_namp == nullptr) {
    libc_errno = EINVAL;
    return -1;
  }

  // Held so that another thread's output cannot come between the fields.
  File::FileLock lock(reinterpret_cast<File *>(stream));
  auto written = write_entry(p, stream);
  if (!written) {
    libc_errno = written.error();
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
