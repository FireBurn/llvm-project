//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of cfsetispeed that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_TERMIOS_LINUX_CFSETISPEED_IMPL_H
#define LLVM_LIBC_SRC_TERMIOS_LINUX_CFSETISPEED_IMPL_H

#include "hdr/types/speed_t.h"
#include "hdr/types/struct_termios.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
ErrorOr<int> cfsetispeed_impl(termios *t, speed_t speed);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_TERMIOS_LINUX_CFSETISPEED_IMPL_H
