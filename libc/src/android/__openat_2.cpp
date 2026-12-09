//===-- Implementation of __openat_2 --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's __openat_2.
///
//===----------------------------------------------------------------------===//

#include "hdr/fcntl_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/android/__openat_2.h"
#include "src/android/fortify.h"
#include "src/fcntl/openat.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __openat_2, (int dirfd, const char *path, int flags)) {
  if ((flags & O_CREAT) != 0 || (flags & O_TMPFILE) == O_TMPFILE)
    fortify::fail("open: called with O_CREAT/O_TMPFILE but no mode");
  return LIBC_NAMESPACE::openat(dirfd, path, flags);
}

} // namespace LIBC_NAMESPACE_DECL
