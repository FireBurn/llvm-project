//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of updwtmpx
///
//===----------------------------------------------------------------------===//

#include "src/utmpx/updwtmpx.h"

#include "hdr/types/struct_utmpx.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/utmpx/utmpx_db.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void, updwtmpx,
                   (const char *wtmpx_file, const struct utmpx *utmpx)) {
  utmpx_db::append(wtmpx_file, utmpx);
}

} // namespace LIBC_NAMESPACE_DECL
