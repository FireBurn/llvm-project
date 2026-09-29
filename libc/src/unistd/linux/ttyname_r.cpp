//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of ttyname_r.
///
//===----------------------------------------------------------------------===//

#include "src/unistd/ttyname_r.h"

#include "hdr/types/size_t.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/unistd/linux/ttyname_r_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, ttyname_r, (int fd, char *buf, size_t buflen)) {
  return internal::ttyname_r_impl(fd, buf, buflen);
}

} // namespace LIBC_NAMESPACE_DECL
