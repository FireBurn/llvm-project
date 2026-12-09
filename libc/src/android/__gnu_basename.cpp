//===-- Implementation of __gnu_basename
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// bionic's name for the GNU basename, which does not modify its argument.
///
//===----------------------------------------------------------------------===//

#include "src/android/__gnu_basename.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(const char *, __gnu_basename, (const char *path)) {
  const char *last = path;
  for (const char *p = path; *p != '\0'; ++p)
    if (*p == '/')
      last = p + 1;
  return last;
}

} // namespace LIBC_NAMESPACE_DECL
