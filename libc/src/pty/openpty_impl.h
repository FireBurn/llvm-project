//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of openpty that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_PTY_OPENPTY_IMPL_H
#define LLVM_LIBC_SRC_PTY_OPENPTY_IMPL_H

#include "hdr/types/struct_termios.h"
#include "hdr/types/struct_winsize.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
ErrorOr<int> openpty_impl(int *primary, int *secondary, char *name,
                          const struct termios *settings,
                          const struct winsize *size);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_PTY_OPENPTY_IMPL_H
