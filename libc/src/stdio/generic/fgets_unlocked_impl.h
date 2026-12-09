//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of fgets and fgets_unlocked
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDIO_GENERIC_FGETS_UNLOCKED_IMPL_H
#define LLVM_LIBC_SRC_STDIO_GENERIC_FGETS_UNLOCKED_IMPL_H

#include "hdr/types/FILE.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// Reads a line without locking the stream. Returns null where there was nothing
// to read or the stream is already in error.
ErrorOr<char *> fgets_unlocked_impl(char *__restrict str, int count,
                                    ::FILE *__restrict raw_stream);

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDIO_GENERIC_FGETS_UNLOCKED_IMPL_H
