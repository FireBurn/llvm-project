//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of strfmon_l
///
//===----------------------------------------------------------------------===//

#include "src/monetary/strfmon_l.h"

#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/monetary/strfmon_impl.h"

#include <stdarg.h>

namespace LIBC_NAMESPACE_DECL {

// No locale here has monetary data of its own, so the locale it is given
// changes nothing.
LLVM_LIBC_FUNCTION(ssize_t, strfmon_l,
                   (char *__restrict s, size_t maxsize, locale_t,
                    const char *__restrict format, ...)) {
  va_list args;
  va_start(args, format);
  auto result = monetary::strfmon(s, maxsize, format, args);
  va_end(args);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return result.value();
}

} // namespace LIBC_NAMESPACE_DECL
