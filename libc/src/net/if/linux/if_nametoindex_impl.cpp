//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of if_nametoindex that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/net/if/linux/if_nametoindex_impl.h"

#include "hdr/errno_macros.h"
#include "hdr/net_if_macros.h"
#include "hdr/sys_ioctl_macros.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/types/struct_ifreq.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/ioctl.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/socket.h"
#include "src/__support/common.h"
#include "src/__support/macros/null_check.h"
#include "src/__support/macros/properties/os.h"
#include "src/string/memory_utils/inline_memcpy.h"

namespace LIBC_NAMESPACE_DECL {

namespace internal {

ErrorOr<unsigned int> if_nametoindex_impl(const char *ifname) {
  LIBC_CRASH_ON_NULLPTR(ifname);

  cpp::string_view name(ifname);
  if (name.empty() || name.size() >= IF_NAMESIZE)
    return Error(ENODEV);

  // Android's SELinux policy allows these ioctls on internet sockets only.
#ifdef LIBC_TARGET_OS_IS_ANDROID
  const int domain = AF_INET;
#else
  const int domain = AF_UNIX;
#endif
  ErrorOr<int> fd =
      linux_syscalls::socket(domain, SOCK_DGRAM | SOCK_CLOEXEC, 0);
  if (!fd.has_value())
    return Error(fd.error());

  struct ifreq ifr;
  inline_memcpy(ifr.ifr_name, name.data(), name.size() + 1);

  ErrorOr<int> ioctl_res = linux_syscalls::ioctl(*fd, SIOCGIFINDEX, &ifr);

  if (ErrorOr<int> res = linux_syscalls::close(*fd); !res.has_value())
    return Error(res.error());

  if (!ioctl_res.has_value())
    return Error(ioctl_res.error());

  return static_cast<unsigned int>(ifr.ifr_ifindex);
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
