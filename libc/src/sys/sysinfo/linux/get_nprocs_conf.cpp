//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of get_nprocs_conf
///
//===----------------------------------------------------------------------===//

#include "src/sys/sysinfo/get_nprocs_conf.h"

#include "src/__support/OSUtil/linux/sysinfo.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// What the machine is configured with rather than what this process may use,
// which only sysfs says. Without it the two are taken to be the same.
LLVM_LIBC_FUNCTION(int, get_nprocs_conf, (void)) {
  return static_cast<int>(
      sysinfo::parse_nproc_with_fallback_from(sysinfo::POSSIBLE_NPROC_PATH));
}

} // namespace LIBC_NAMESPACE_DECL
