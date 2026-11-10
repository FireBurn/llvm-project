//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of android_getaddrinfofornet.
///
//===----------------------------------------------------------------------===//

#include "src/android/android_getaddrinfofornet.h"
#include "hdr/errno_macros.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/netdb_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_addrinfo.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "hdr/types/struct_sockaddr_in6.h"
#include "hdr/types/struct_sockaddr_storage.h"
#include "hdr/types/struct_sockaddr_un.h"
#include "hdr/types/struct_timeval.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/CPP/stringstream.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/connect.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/recvfrom.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sendto.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/setsockopt.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/socket.h"
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/netdb/free_addresses.h"
#include "src/netdb/getaddrinfo.h"

namespace LIBC_NAMESPACE_DECL {
// Android resolves names in netd, reached through dnsproxyd, using the DNS
// settings of the network chosen by id. The mark is netd's to apply. Where
// there is no dnsproxyd this is getaddrinfo.

static bool read_exact(int fd, void *buffer, size_t size) {
  char *to = static_cast<char *>(buffer);
  while (size != 0) {
    ErrorOr<ssize_t> got =
        linux_syscalls::recvfrom(fd, to, size, MSG_WAITALL, nullptr, nullptr);
    if (!got && got.error() == EINTR)
      continue;
    if (!got || *got <= 0)
      return false;
    to += *got;
    size -= static_cast<size_t>(*got);
  }
  return true;
}

static bool send_exact(int fd, cpp::string_view text) {
  while (!text.empty()) {
    ErrorOr<ssize_t> sent = linux_syscalls::sendto(fd, text.data(), text.size(),
                                                   MSG_NOSIGNAL, nullptr, 0);
    if (!sent && sent.error() == EINTR)
      continue;
    if (!sent || *sent <= 0)
      return false;
    text.remove_prefix(static_cast<size_t>(*sent));
  }
  return true;
}

static bool read_word(int fd, uint32_t &value) {
  unsigned char bytes[4];
  if (!read_exact(fd, bytes, sizeof(bytes)))
    return false;
  value = (uint32_t(bytes[0]) << 24) | (uint32_t(bytes[1]) << 16) |
          (uint32_t(bytes[2]) << 8) | uint32_t(bytes[3]);
  return true;
}

// The proxy splits what it is sent at spaces, and takes quotes.
static bool valid_argument(const char *value) {
  if (value == nullptr)
    return true;
  for (const char c : cpp::string_view(value))
    if (cpp::string_view(" \t\r\n^\'\"").contains(c))
      return false;
  return true;
}

// The dnsproxyd wire protocol uses Bionic's flag values.
static int proxy_flags(int flags) {
  return (flags & (AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST)) |
         ((flags & AI_NUMERICSERV) ? 0x0008 : 0) |
         ((flags & AI_ADDRCONFIG) ? 0x0400 : 0);
}

namespace {

struct Entry {
  addrinfo info;
  sockaddr_storage address;
};

} // anonymous namespace

// Whether an address of the family has this size.
static bool is_address_size(uint32_t family, uint32_t size) {
  return (family == AF_INET && size == sizeof(sockaddr_in)) ||
         (family == AF_INET6 && size == sizeof(sockaddr_in6));
}

static int read_record(int fd, Entry *entry) {
  uint32_t flags, family, type, protocol, addr_len, name_len;
  if (!read_word(fd, flags) || !read_word(fd, family) || !read_word(fd, type) ||
      !read_word(fd, protocol) || !read_word(fd, addr_len) ||
      !is_address_size(family, addr_len) ||
      !read_exact(fd, &entry->address, addr_len) || !read_word(fd, name_len) ||
      name_len > 1024)
    return EAI_FAIL;

  entry->info.ai_flags = flags & (AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST);
  if (flags & 0x0008)
    entry->info.ai_flags |= AI_NUMERICSERV;
  if (flags & 0x0400)
    entry->info.ai_flags |= AI_ADDRCONFIG;
  entry->info.ai_family = family;
  entry->info.ai_socktype = type;
  entry->info.ai_protocol = protocol;
  entry->info.ai_addrlen = addr_len;
  entry->info.ai_addr = reinterpret_cast<sockaddr *>(&entry->address);
  if (name_len) {
    entry->info.ai_canonname = static_cast<char *>(::malloc(name_len));
    if (!entry->info.ai_canonname)
      return EAI_MEMORY;
    if (!read_exact(fd, entry->info.ai_canonname, name_len) ||
        entry->info.ai_canonname[name_len - 1] != '\0')
      return EAI_FAIL;
  }
  return 0;
}

static int read_response(int fd, addrinfo **result) {
  char code[4];
  if (!read_exact(fd, code, sizeof(code)))
    return EAI_AGAIN;
  if (code[0] != '2' || code[1] != '2' || code[2] != '2' || code[3])
    return EAI_NODATA;

  addrinfo **next = result;
  for (unsigned count = 0; count < 1024; ++count) {
    uint32_t more;
    if (!read_word(fd, more))
      return EAI_FAIL;
    if (!more)
      return *result ? 0 : EAI_NODATA;
    if (more != 1)
      return EAI_FAIL;
    auto *entry = static_cast<Entry *>(::malloc(sizeof(Entry)));
    if (!entry)
      return EAI_MEMORY;
    *entry = {};
    *next = &entry->info;
    next = &entry->info.ai_next;
    if (int status = read_record(fd, entry))
      return status;
  }
  return EAI_OVERFLOW;
}

// Connects to the proxy, for no longer than 15 seconds at each step.
static ErrorOr<int> connect_to_proxy() {
  ErrorOr<int> fd =
      linux_syscalls::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (!fd)
    return fd;
  sockaddr_un endpoint = {AF_UNIX, "/dev/socket/dnsproxyd"};
  timeval timeout = {15, 0};
  ErrorOr<int> result = linux_syscalls::setsockopt(*fd, SOL_SOCKET, SO_RCVTIMEO,
                                                   &timeout, sizeof(timeout));
  if (result)
    result = linux_syscalls::setsockopt(*fd, SOL_SOCKET, SO_SNDTIMEO, &timeout,
                                        sizeof(timeout));
  if (result)
    result = linux_syscalls::connect(
        *fd, reinterpret_cast<sockaddr *>(&endpoint), sizeof(endpoint));
  if (result)
    return fd;
  linux_syscalls::close(*fd);
  return result;
}

LLVM_LIBC_FUNCTION(int, android_getaddrinfofornet,
                   (const char *nodename, const char *servname,
                    const addrinfo *hints, unsigned netid, unsigned,
                    addrinfo **result)) {
  if (!result)
    return EAI_FAIL;
  *result = nullptr;
  if (!nodename || (hints && (hints->ai_flags & AI_NUMERICHOST)))
    return LIBC_NAMESPACE::getaddrinfo(nodename, servname, hints, result);
  if (hints && (hints->ai_flags & ~AI_MASK))
    return EAI_BADFLAGS;

  addrinfo numeric = hints ? *hints : addrinfo{};
  numeric.ai_flags |= AI_NUMERICHOST;
  if (LIBC_NAMESPACE::getaddrinfo(nodename, servname, &numeric, result) == 0)
    return 0;
  if (!valid_argument(nodename) || !valid_argument(servname))
    return EAI_NONAME;

  char buffer[1024];
  cpp::StringStream command(buffer);
  command << "getaddrinfo " << nodename << ' ' << (servname ? servname : "^");
  if (hints != nullptr)
    command << ' ' << proxy_flags(hints->ai_flags) << ' ' << hints->ai_family
            << ' ' << hints->ai_socktype << ' ' << hints->ai_protocol;
  else
    command << " -1 -1 -1 -1";
  command << ' ' << netid << cpp::StringStream::ENDS;
  if (command.overflow())
    return EAI_NONAME;

  ErrorOr<int> fd = connect_to_proxy();
  if (!fd) {
    // There is no socket to ask with, which is not the name server's fault.
    if (fd.error() == EMFILE || fd.error() == ENFILE || fd.error() == ENOMEM ||
        fd.error() == ENOBUFS) {
      libc_errno = fd.error();
      return EAI_SYSTEM;
    }
    if (fd.error() == ENOENT)
      return LIBC_NAMESPACE::getaddrinfo(nodename, servname, hints, result);
    return EAI_AGAIN;
  }
  const int status =
      send_exact(*fd, command.str()) ? read_response(*fd, result) : EAI_AGAIN;
  linux_syscalls::close(*fd);
  if (status != 0) {
    internal::free_addresses(*result);
    *result = nullptr;
  }
  return status;
}

} // namespace LIBC_NAMESPACE_DECL
