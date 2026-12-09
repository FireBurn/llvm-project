//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Checks shared by the _FORTIFY_SOURCE entry points.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID_FORTIFY_H
#define LLVM_LIBC_SRC_ANDROID_FORTIFY_H

#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/OSUtil/io.h"
#include "src/__support/abort_message.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/optimization.h"
#include "src/stdlib/abort.h"

namespace LIBC_NAMESPACE_DECL {
namespace fortify {

// Reports the overflow where a crash dump will show it, then aborts.
[[noreturn]] LIBC_INLINE void fail(const char *what) {
  write_to_stderr("FORTIFY: ");
  write_to_stderr(what);
  write_to_stderr("\n");
  abort_message::set(what);
  LIBC_NAMESPACE::abort();
}

LIBC_INLINE void check_access(const char *what, size_t count, size_t size) {
  if (LIBC_UNLIKELY(count > size))
    fail(what);
}

// As check_access, for system calls that cannot report more than SSIZE_MAX.
LIBC_INLINE void check_io_count(const char *what, size_t count, size_t size) {
  if (LIBC_UNLIKELY(count > SIZE_MAX / 2))
    fail("count > SSIZE_MAX");
  check_access(what, count, size);
}

// The length of s, which must be terminated within size bytes.
LIBC_INLINE size_t checked_length(const char *s, size_t size) {
  for (size_t i = 0; i < size; ++i)
    if (s[i] == '\0')
      return i;
  fail("strlen: detected read past end of buffer");
}

LIBC_INLINE void check_fd_set(int fd, size_t set_len, size_t needed) {
  if (LIBC_UNLIKELY(fd < 0))
    fail("fd_set: file descriptor < 0");
  if (LIBC_UNLIKELY(static_cast<size_t>(fd) >= 8 * needed))
    fail("fd_set: file descriptor >= FD_SETSIZE");
  if (LIBC_UNLIKELY(set_len < needed))
    fail("fd_set: set is too small");
}

} // namespace fortify
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID_FORTIFY_H
