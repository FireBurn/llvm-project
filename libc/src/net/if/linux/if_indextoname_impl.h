//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of if_indextoname that other functions share
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NET_IF_LINUX_IF_INDEXTONAME_IMPL_H
#define LLVM_LIBC_SRC_NET_IF_LINUX_IF_INDEXTONAME_IMPL_H

#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {
ErrorOr<char *> if_indextoname_impl(unsigned int ifindex, char *ifname);
} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NET_IF_LINUX_IF_INDEXTONAME_IMPL_H
