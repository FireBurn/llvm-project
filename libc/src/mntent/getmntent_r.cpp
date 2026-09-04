//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getmntent_r
///
//===----------------------------------------------------------------------===//

#include "src/mntent/getmntent_r.h"

#include "hdr/types/FILE.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/mntent/getmntent_r_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(struct mntent *, getmntent_r,
                   (::FILE *__restrict stream, struct mntent *__restrict entry,
                    char *__restrict buffer, int bufsize)) {
  auto result = internal::getmntent_r_impl(stream, entry, buffer, bufsize);
  if (!result) {
    libc_errno = result.error();
    return nullptr;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
