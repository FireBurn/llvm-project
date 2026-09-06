//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sgetsgent
///
//===----------------------------------------------------------------------===//

#include "src/gshadow/sgetsgent.h"

#include "hdr/errno_macros.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/common.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/gshadow/sgetsgent_r_impl.h"

namespace LIBC_NAMESPACE_DECL {

// The entry the last call returned, which the next one overwrites.
static struct sgrp entry;
static LIBC_CONSTINIT DynamicBuffer buffer;

LLVM_LIBC_FUNCTION(struct sgrp *, sgetsgent, (const char *s)) {
  struct sgrp *result = nullptr;
  int err = buffer.reserve(1) ? 0 : ENOMEM;
  while (err == 0) {
    err = internal::sgetsgent_r_impl(s, &entry, buffer.span().data(),
                                     buffer.capacity(), &result);
    if (err != ERANGE)
      break;
    err = buffer.grow() ? 0 : ENOMEM;
  }
  if (err != 0) {
    libc_errno = err;
    return nullptr;
  }
  return result;
}

} // namespace LIBC_NAMESPACE_DECL
