//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __openat_2.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID___OPENAT_2_H
#define LLVM_LIBC_SRC_ANDROID___OPENAT_2_H

#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

int __openat_2(int dirfd, const char *path, int flags);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID___OPENAT_2_H
