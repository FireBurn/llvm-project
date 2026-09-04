//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getlogin_r
///
//===----------------------------------------------------------------------===//

#include "src/unistd/getlogin_r.h"

#include "hdr/types/size_t.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/unistd/getlogin_r_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, getlogin_r, (char *buf, size_t bufsize)) {
  return internal::getlogin_r_impl(buf, bufsize);
}

} // namespace LIBC_NAMESPACE_DECL
