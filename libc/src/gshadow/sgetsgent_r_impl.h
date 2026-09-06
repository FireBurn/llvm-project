//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sgetsgent_r that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_GSHADOW_SGETSGENT_R_IMPL_H
#define LLVM_LIBC_SRC_GSHADOW_SGETSGENT_R_IMPL_H

#include "hdr/types/size_t.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
int sgetsgent_r_impl(const char *s, struct sgrp *sgbuf, char *buf,
                     size_t buflen, struct sgrp **sgbufp);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_GSHADOW_SGETSGENT_R_IMPL_H
