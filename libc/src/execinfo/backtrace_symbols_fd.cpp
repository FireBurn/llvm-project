//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of backtrace_symbols_fd
///
//===----------------------------------------------------------------------===//

#include "src/execinfo/backtrace_symbols_fd.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/write.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/execinfo/backtrace_line.h"

namespace LIBC_NAMESPACE_DECL {

static void write_all(int fd, const char *text, size_t length) {
  size_t done = 0;
  while (done < length) {
    const ErrorOr<ssize_t> written =
        linux_syscalls::write(fd, text + done, length - done);
    if (!written && written.error() == EINTR)
      continue;
    if (!written || *written <= 0)
      return;
    done += static_cast<size_t>(*written);
  }
}

// One line per address, in the form the other implementations use. Nothing is
// allocated, so unlike backtrace_symbols this works when the heap is damaged.
// It takes the lock of the dynamic loader, so a handler that interrupts dlopen
// must not call it.
LLVM_LIBC_FUNCTION(void, backtrace_symbols_fd,
                   (void *const *buffer, int size, int fd)) {
  if (buffer == nullptr)
    return;

  for (int i = 0; i < size; ++i) {
    char line[execinfo::MAX_LINE];
    char *const end = line + sizeof(line) - 1;
    char *out = execinfo::put_line(line, end, buffer[i]);
    out = execinfo::put(out, end, '\n');

    write_all(fd, line, static_cast<size_t>(out - line));
  }
}

} // namespace LIBC_NAMESPACE_DECL
