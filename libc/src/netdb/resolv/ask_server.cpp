//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Sending a question to one name server and waiting for its answer.
///
//===----------------------------------------------------------------------===//

#include "src/netdb/resolv/ask_server.h"

#include "hdr/errno_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/time_macros.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_pollfd.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "hdr/types/struct_sockaddr_in6.h"
#include "hdr/types/struct_timespec.h"
#include "hdr/types/time_t.h"
#include "include/llvm-libc-macros/linux/poll-macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/connect.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/ppoll.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/recvfrom.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sendto.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/socket.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/time/clock_gettime.h"
#include "src/string/memory_utils/inline_memcpy.h"

namespace LIBC_NAMESPACE_DECL {
namespace resolv {

static ErrorOr<int> connect_to(int fd, const Nameserver &server) {
  if (server.family == AF_INET) {
    struct sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_port = server.port;
    inline_memcpy(&to.sin_addr, server.bytes, 4);
    return linux_syscalls::connect(fd, reinterpret_cast<struct sockaddr *>(&to),
                                   sizeof(to));
  }
  struct sockaddr_in6 to = {};
  to.sin6_family = AF_INET6;
  to.sin6_port = server.port;
  to.sin6_scope_id = server.scope;
  inline_memcpy(&to.sin6_addr, server.bytes, 16);
  return linux_syscalls::connect(fd, reinterpret_cast<struct sockaddr *>(&to),
                                 sizeof(to));
}

static ErrorOr<int64_t> monotonic_ns() {
  struct timespec now;
  const ErrorOr<int> result = internal::clock_gettime(CLOCK_MONOTONIC, &now);
  if (!result)
    return Error(result.error());
  return static_cast<int64_t>(now.tv_sec) * 1'000'000'000 + now.tv_nsec;
}

// Waits on a connected socket, from which the kernel drops what any other
// address sent. A reply to some other question does not end the wait.
static size_t wait_for_reply(int fd, size_t timeout_seconds,
                             const unsigned char *message,
                             unsigned char *answer, size_t capacity) {
  const ErrorOr<int64_t> start = monotonic_ns();
  if (!start)
    return 0;
  const int64_t end =
      *start + static_cast<int64_t>(timeout_seconds) * 1'000'000'000;
  for (;;) {
    const ErrorOr<int64_t> now = monotonic_ns();
    if (!now || *now >= end)
      return 0;
    const int64_t left = end - *now;
    struct pollfd waiting = {fd, POLLIN, 0};
    struct timespec timeout = {static_cast<time_t>(left / 1'000'000'000),
                               static_cast<long>(left % 1'000'000'000)};
    const ErrorOr<int> ready =
        linux_syscalls::ppoll(&waiting, 1, &timeout, nullptr);
    if (!ready && ready.error() == EINTR)
      continue;
    if (!ready || *ready <= 0)
      return 0;

    const ErrorOr<ssize_t> received =
        linux_syscalls::recvfrom(fd, answer, capacity, 0, nullptr, nullptr);
    if (!received)
      return 0;
    // The first two bytes are the identifier of the question.
    if (*received >= 2 && answer[0] == message[0] && answer[1] == message[1])
      return static_cast<size_t>(*received);
  }
}

size_t ask_server(const Nameserver &server, size_t timeout_seconds,
                  const unsigned char *message, size_t length,
                  unsigned char *answer, size_t capacity) {
  if (length < 2)
    return 0;
  const ErrorOr<int> fd =
      linux_syscalls::socket(server.family, SOCK_DGRAM | SOCK_CLOEXEC, 0);
  if (!fd)
    return 0;
  size_t received = 0;
  if (connect_to(*fd, server) &&
      linux_syscalls::sendto(*fd, message, length, 0, nullptr, 0))
    received = wait_for_reply(*fd, timeout_seconds, message, answer, capacity);
  linux_syscalls::close(*fd);
  return received;
}

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL
