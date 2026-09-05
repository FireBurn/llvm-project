//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getutxline
///
//===----------------------------------------------------------------------===//

#include "src/utmpx/getutxline.h"

#include "hdr/types/struct_utmpx.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/utmpx/utmpx_db.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(struct utmpx *, getutxline, (const struct utmpx *line)) {
  return utmpx_db::find_line(line);
}

} // namespace LIBC_NAMESPACE_DECL
