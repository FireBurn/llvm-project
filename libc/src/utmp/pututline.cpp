//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of pututline
///
//===----------------------------------------------------------------------===//

#include "src/utmp/pututline.h"

#include "hdr/types/struct_utmp.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/utmp/utmp_record.h"
#include "src/utmpx/utmpx_db.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(struct utmp *, pututline, (const struct utmp *utmp)) {
  auto result = utmpx_db::put(as_utmpx(utmp));
  if (!result) {
    libc_errno = result.error();
    return nullptr;
  }
  return as_utmp(result.value());
}

} // namespace LIBC_NAMESPACE_DECL
