//===-- Implementation of __FD_CLR_chk
//--------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __FD_CLR_chk.
///
//===----------------------------------------------------------------------===//

#include "src/android/__FD_CLR_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void, __FD_CLR_chk, (int fd, fd_set *set, size_t set_len)) {
  fortify::check_fd_set(fd, set_len, sizeof(fd_set));
  reinterpret_cast<unsigned long *>(
      set)[static_cast<size_t>(fd) / (8 * sizeof(long))] &=
      ~(1UL << (static_cast<size_t>(fd) % (8 * sizeof(long))));
}

} // namespace LIBC_NAMESPACE_DECL
