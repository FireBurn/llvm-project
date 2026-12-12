//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __getcwd_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__getcwd_chk.h"
#include "hdr/errno_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getcwd.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __getcwd_chk,
                   (char *buf, size_t size, size_t buf_size)) {
  fortify::check_access("getcwd: prevented write past end of buffer", size,
                        buf_size);
  // The headers call this only where they know the size of the buffer, so it is
  // never null.
  if (size == 0) {
    libc_errno = EINVAL;
    return nullptr;
  }
  auto result = linux_syscalls::getcwd(buf, size);
  if (!result) {
    libc_errno = result.error();
    return nullptr;
  }
  return buf;
}

} // namespace LIBC_NAMESPACE_DECL
