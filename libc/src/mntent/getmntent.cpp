//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getmntent
///
//===----------------------------------------------------------------------===//

#include "src/mntent/getmntent.h"

#include "hdr/types/FILE.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/mntent/getmntent_r_impl.h"
#include "src/mntent/mntent_utils.h"

namespace LIBC_NAMESPACE_DECL {

// getmntent is not reentrant: the entry it returns points into a buffer
// shared by every caller in the process.
static struct mntent entry;
static char buffer[mntent::LINE_SIZE];

LLVM_LIBC_FUNCTION(struct mntent *, getmntent, (::FILE * stream)) {
  auto result =
      internal::getmntent_r_impl(stream, &entry, buffer, mntent::LINE_SIZE);
  if (!result) {
    libc_errno = result.error();
    return nullptr;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
