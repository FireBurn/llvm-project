//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sgetspent_r
///
//===----------------------------------------------------------------------===//

#include "src/shadow/sgetspent_r.h"

#include "hdr/types/struct_spwd.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/shadow/sgetspent_r_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sgetspent_r,
                   (const char *s, struct spwd *spbuf, char *buf, size_t buflen,
                    struct spwd **spbufp)) {
  return internal::sgetspent_r_impl(s, spbuf, buf, buflen, spbufp);
}

} // namespace LIBC_NAMESPACE_DECL
