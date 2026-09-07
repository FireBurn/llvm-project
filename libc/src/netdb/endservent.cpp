//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of endservent
///
//===----------------------------------------------------------------------===//

#include "src/netdb/endservent.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/resolv/services.h"
#include "src/netdb/serv_storage.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void, endservent, (void)) {
  internal::serv_storage().restart();
  resolv::stop_services();
}

} // namespace LIBC_NAMESPACE_DECL
