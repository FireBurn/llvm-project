//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __loader_dlopen.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID_LOADER_DLOPEN_H
#define LLVM_LIBC_SRC_ANDROID_LOADER_DLOPEN_H

#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

void *__loader_dlopen(const char *filename, int flags, const void *caller);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID_LOADER_DLOPEN_H
