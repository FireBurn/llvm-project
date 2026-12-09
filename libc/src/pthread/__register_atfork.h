//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __register_atfork.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_PTHREAD___REGISTER_ATFORK_H
#define LLVM_LIBC_SRC_PTHREAD___REGISTER_ATFORK_H

#include "src/__support/macros/config.h"

#include <pthread.h> // For __atfork_callback_t

namespace LIBC_NAMESPACE_DECL {

int __register_atfork(__atfork_callback_t prepare, __atfork_callback_t parent,
                      __atfork_callback_t child, void *dso);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_PTHREAD___REGISTER_ATFORK_H
