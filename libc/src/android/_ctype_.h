//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for _ctype_.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID__CTYPE__H
#define LLVM_LIBC_SRC_ANDROID__CTYPE__H

#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// Points at a table indexed by c + 1, for EOF through 255.
extern const char *_ctype_;

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID__CTYPE__H
