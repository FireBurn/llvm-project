//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of get_nprocs
///
//===----------------------------------------------------------------------===//

#include "src/sys/sysinfo/get_nprocs.h"

#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/sys/sysinfo/linux/get_nprocs_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, get_nprocs, (void)) {
  return internal::get_nprocs_impl();
}

} // namespace LIBC_NAMESPACE_DECL
