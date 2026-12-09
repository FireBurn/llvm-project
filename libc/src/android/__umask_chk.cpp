//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __umask_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__umask_chk.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/umask.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(mode_t, __umask_chk, (mode_t mode)) {
  if ((mode & 0777) != mode)
    fortify::fail("umask: called with invalid mask");
  return linux_syscalls::umask(mode);
}

} // namespace LIBC_NAMESPACE_DECL
