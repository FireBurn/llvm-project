//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of ttyname_r that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/unistd/linux/ttyname_r_impl.h"

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/limits_macros.h"
#include "hdr/sys_ioctl_macros.h" // For ioctl numbers.
#include "hdr/types/size_t.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/OSUtil/linux/stat/stat_at.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/ioctl.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/readlink.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/termios/linux/kernel_termios.h"
#include <asm/ioctls.h> // Safe to include without the risk of name pollution.

namespace LIBC_NAMESPACE_DECL {

// "/proc/self/fd/" plus the widest decimal an int reaches, plus a
// terminator.
static constexpr size_t PROC_PATH_SIZE = sizeof("/proc/self/fd/") + 11;

static void proc_path(int fd, char (&out)[PROC_PATH_SIZE]) {
  constexpr char PREFIX[] = "/proc/self/fd/";
  size_t i = 0;
  for (; i < sizeof(PREFIX) - 1; ++i)
    out[i] = PREFIX[i];

  char digits[12];
  size_t len = 0;
  unsigned value = static_cast<unsigned>(fd);
  do {
    digits[len++] = static_cast<char>('0' + value % 10);
    value /= 10;
  } while (value != 0);
  while (len > 0)
    out[i++] = digits[--len];
  out[i] = '\0';
}

namespace internal {

int ttyname_r_impl(int fd, char *buf, size_t buflen) {
  if (buf == nullptr)
    return EINVAL;
  if (buflen == 0)
    return ERANGE;

  // Only a terminal has a terminal name. This is the check isatty makes: a
  // character device which is not a tty, /dev/null among them, fails it.
  LIBC_NAMESPACE::kernel_termios attributes;
  auto tty = linux_syscalls::ioctl(fd, TCGETS, &attributes);
  if (!tty)
    return tty.error();

  char path[PROC_PATH_SIZE];
  proc_path(fd, path);

  // readlink does not terminate what it writes, and reports truncation only by
  // filling the buffer.
  char name[TTY_NAME_MAX + 1];
  auto link = linux_syscalls::readlink(path, name, sizeof(name));
  if (!link)
    return link.error();
  size_t length = static_cast<size_t>(link.value());
  if (length >= sizeof(name) || length >= buflen)
    return ERANGE;
  name[length] = '\0';

  // The name may be of a terminal since removed, or one in another mount
  // namespace, and then names nothing here or something else.
  struct stat opened;
  struct stat named;
  if (!internal::stat_at(fd, "", AT_EMPTY_PATH, &opened) ||
      !internal::stat_at(AT_FDCWD, name, 0, &named) ||
      opened.st_dev != named.st_dev || opened.st_ino != named.st_ino)
    return ENODEV;

  inline_memcpy(buf, name, length + 1);
  return 0;
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
