//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of sethostent
///
//===----------------------------------------------------------------------===//

#include "src/netdb/sethostent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/hosts_storage.h"
#include "src/netdb/resolv/hosts.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void, sethostent, (int stayopen)) {
  internal::hosts_storage().restart();
  resolv::rewind_hosts(stayopen != 0);
}

} // namespace LIBC_NAMESPACE_DECL
