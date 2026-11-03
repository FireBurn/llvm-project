//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fgetspent_r
///
//===----------------------------------------------------------------------===//

#include "src/shadow/fgetspent_r.h"

#include "hdr/errno_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/struct_spwd.h"
#include "src/__support/CPP/span.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/pwd/stream_entry.h"
#include "src/shadow/shadow_utils.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, fgetspent_r,
                   (::FILE * stream, struct spwd *spbuf, char *buf,
                    size_t buflen, struct spwd **spbufp)) {
  if (spbufp != nullptr)
    *spbufp = nullptr;
  if (stream == nullptr || spbuf == nullptr || buf == nullptr ||
      spbufp == nullptr)
    return EINVAL;
  const ErrorOr<int> result = pwd::read_entry(
      reinterpret_cast<File *>(stream), spbuf, cpp::span<char>(buf, buflen));
  if (!result.has_value())
    return result.error();
  *spbufp = spbuf;
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
