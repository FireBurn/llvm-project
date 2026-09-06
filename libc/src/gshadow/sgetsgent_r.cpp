//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sgetsgent_r
///
//===----------------------------------------------------------------------===//

#include "src/gshadow/sgetsgent_r.h"

#include "hdr/types/struct_sgrp.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/gshadow/sgetsgent_r_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, sgetsgent_r,
                   (const char *s, struct sgrp *sgbuf, char *buf, size_t buflen,
                    struct sgrp **sgbufp)) {
  return internal::sgetsgent_r_impl(s, sgbuf, buf, buflen, sgbufp);
}

} // namespace LIBC_NAMESPACE_DECL
