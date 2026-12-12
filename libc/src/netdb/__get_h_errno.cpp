//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Bionic's name for the location of h_errno.
///
//===----------------------------------------------------------------------===//

#include "src/netdb/__get_h_errno.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/netdb/__h_errno_location.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int *, __get_h_errno, (void)) {
  return internal::h_errno_location_impl();
}

} // namespace LIBC_NAMESPACE_DECL
