//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The socket that the interface lookups make their ioctl calls on
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_NET_IF_LINUX_INTERFACE_SOCKET_H
#define LLVM_LIBC_SRC_NET_IF_LINUX_INTERFACE_SOCKET_H

#include "hdr/sys_socket_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/socket.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

LIBC_INLINE ErrorOr<int> open_interface_socket() {
#ifdef LIBC_TARGET_OS_IS_ANDROID
  // Android's SELinux policy allows these ioctls on internet sockets only.
  constexpr int DOMAIN = AF_INET;
#else
  constexpr int DOMAIN = AF_UNIX;
#endif
  return linux_syscalls::socket(DOMAIN, SOCK_DGRAM | SOCK_CLOEXEC, 0);
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_NET_IF_LINUX_INTERFACE_SOCKET_H
