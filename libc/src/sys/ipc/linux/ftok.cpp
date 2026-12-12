//===-- Linux implementation of ftok --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "src/sys/ipc/ftok.h"

#include "hdr/fcntl_macros.h" // For AT_FDCWD.
#include "hdr/types/struct_stat.h"
#include "src/__support/OSUtil/linux/stat/stat_via_statx.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(key_t, ftok, (const char *path, int id)) {
  struct stat xbuf;

  auto err = internal::stat_via_statx(AT_FDCWD, path, 0, &xbuf);

  if (!err.has_value()) {
    libc_errno = err.error();
    return -1;
  }

  // key layout based on user input and file stats metadata
  // 31            24              16             0
  // +-------------+---------------+--------------+
  // user input id + minor dev num + file inode num
  return static_cast<key_t>(((id & 0xff) << 24) |
                            ((static_cast<int>(xbuf.st_dev) & 0xff) << 16) |
                            (static_cast<int>(xbuf.st_ino) & 0xffff));
}

} // namespace LIBC_NAMESPACE_DECL
