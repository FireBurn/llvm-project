//===-- Implementation of __getcwd_chk ---*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/android/__getcwd_chk.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/fortify.h"
#include "src/unistd/getcwd.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, __getcwd_chk,
                   (char *buf, size_t size, size_t buf_size)) {
  fortify::check_access("getcwd: prevented write past end of buffer", size,
                        buf_size);
  return LIBC_NAMESPACE::getcwd(buf, size);
}

} // namespace LIBC_NAMESPACE_DECL
