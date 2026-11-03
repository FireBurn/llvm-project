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

#include "hdr/fcntl_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/read.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/str_to_integer.h"
#include "src/sys/sysinfo/linux/get_nprocs_impl.h"

namespace LIBC_NAMESPACE_DECL {

// How many processors a list such as "0-3,8" holds, or 0 if it is not one.
static int count_processors(const char *list) {
  int count = 0;
  for (;;) {
    auto first = internal::strtointeger<int>(list, 10);
    if (first.has_error() || first.parsed_len == 0)
      return 0;
    list += first.parsed_len;
    int last = first.value;
    if (*list == '-') {
      auto end = internal::strtointeger<int>(++list, 10);
      if (end.has_error() || end.parsed_len == 0 || end.value < first.value)
        return 0;
      list += end.parsed_len;
      last = end.value;
    }
    count += last - first.value + 1;
    if (*list != ',')
      return count;
    ++list;
  }
}

// What the machine is configured with rather than what this process may use,
// which only sysfs says. Without it the two are taken to be the same.
LLVM_LIBC_FUNCTION(int, get_nprocs_conf, (void)) {
  int count = 0;
  const auto fd = linux_syscalls::open("/sys/devices/system/cpu/possible",
                                       O_RDONLY | O_CLOEXEC, 0);
  if (fd) {
    char list[256];
    const auto size = linux_syscalls::read(*fd, list, sizeof(list) - 1);
    linux_syscalls::close(*fd);
    if (size && *size > 0) {
      list[*size] = '\0';
      count = count_processors(list);
    }
  }
  return count > 0 ? count : internal::get_nprocs_impl();
}

} // namespace LIBC_NAMESPACE_DECL
