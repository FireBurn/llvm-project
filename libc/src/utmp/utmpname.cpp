//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of utmpname
///
//===----------------------------------------------------------------------===//

#include "src/utmp/utmpname.h"

#include "hdr/limits_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_length.h"
#include "src/utmpx/utmpx_db.h"

namespace LIBC_NAMESPACE_DECL {

// The same file the utmpx calls read, so pointing one of the two elsewhere
// points both.
LLVM_LIBC_FUNCTION(int, utmpname, (const char *file)) {
  // The caller's string need not outlive the call.
  static char name[PATH_MAX];
  if (file == nullptr)
    return -1;
  const size_t size = internal::string_length(file) + 1;
  if (size > sizeof(name))
    return -1;
  utmpx_db::close();
  inline_memcpy(name, file, size);
  utmpx_db::path = name;
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
