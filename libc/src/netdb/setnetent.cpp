//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of setnetent
///
//===----------------------------------------------------------------------===//

#include "src/netdb/setnetent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/net_storage.h"
#include "src/netdb/resolv/networks.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void, setnetent, (int stayopen)) {
  internal::net_storage().restart();
  resolv::rewind_networks(stayopen != 0);
}

} // namespace LIBC_NAMESPACE_DECL
