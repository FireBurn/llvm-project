//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getmntent_r that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_MNTENT_GETMNTENT_R_IMPL_H
#define LLVM_LIBC_SRC_MNTENT_GETMNTENT_R_IMPL_H

#include "hdr/types/FILE.h"
#include "hdr/types/struct_mntent.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
ErrorOr<struct mntent *> getmntent_r_impl(::FILE *__restrict stream,
                                          struct mntent *__restrict entry,
                                          char *__restrict buffer, int bufsize);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_MNTENT_GETMNTENT_R_IMPL_H
