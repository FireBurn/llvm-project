//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Turning a name into addresses
///
//===----------------------------------------------------------------------===//

#include "src/netdb/resolv/lookup.h"

#include "hdr/errno_macros.h"
#include "hdr/netdb_macros.h"
#include "hdr/sys_socket_macros.h"
#include "src/__support/CPP/span.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getrandom.h"
#include "src/__support/ctype_utils.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/macros/config.h"
#include "src/net/if/linux/if_nametoindex_impl.h"
#include "src/netdb/resolv/ask_server.h"
#include "src/netdb/resolv/dns_message.h"
#include "src/netdb/resolv/numeric_address.h"
#include "src/netdb/resolv/resolv_conf.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {
namespace resolv {

// Whether two names are the same, which they are without regard to case.
static bool same_name(const char *a, const char *b) {
  for (;; ++a, ++b) {
    if (internal::tolower(*a) != internal::tolower(*b))
      return false;
    if (*a == '\0')
      return true;
  }
}

// Adds one address to the answer, if there is room for it.
static void add(Address *out, size_t capacity, size_t &count, int family,
                const unsigned char *bytes, size_t size) {
  if (count >= capacity)
    return;
  Address &entry = out[count];
  entry.family = family;
  inline_memcpy(entry.bytes, bytes, size);
  entry.scope = 0;
  ++count;
}

// Keeps the name an answer really came under, but only the first one: what a
// caller is told is the name the whole lookup ended up at.
static void remember_canonical(char *canonical, const char *name) {
  if (canonical == nullptr || canonical[0] != '\0' || name == nullptr)
    return;
  const size_t length = internal::string_length(name);
  if (length > MAX_NAME)
    return;
  inline_memcpy(canonical, name, length);
  canonical[length] = '\0';
}

// The name written as an address, which needs no lookup at all.
static int from_numeric(const char *name, int family, Address *out,
                        size_t capacity, size_t &count) {
  unsigned char bytes[16];
  if (family == AF_UNSPEC || family == AF_INET) {
    if (read_numeric(AF_INET, name, bytes)) {
      add(out, capacity, count, AF_INET, bytes, 4);
      return 1;
    }
  }
  if (family == AF_UNSPEC || family == AF_INET6) {
    // A version six address may name the interface it is on after a percent
    // sign, which is not part of the address.
    char plain[64];
    const char *percent = nullptr;
    for (const char *p = name; *p != '\0'; ++p)
      if (*p == '%') {
        percent = p;
        break;
      }
    const char *text = name;
    if (percent != nullptr) {
      const size_t length = static_cast<size_t>(percent - name);
      if (length >= sizeof(plain))
        return 0;
      inline_memcpy(plain, name, length);
      plain[length] = '\0';
      text = plain;
    }
    if (read_numeric(AF_INET6, text, bytes)) {
      add(out, capacity, count, AF_INET6, bytes, 16);
      // The interface is a number or its name, and the address is no use
      // without one it can be reached through, so an unknown name fails.
      if (percent != nullptr && count > 0) {
        const char *scope = percent + 1;
        uint32_t id = 0;
        if (*scope >= '0' && *scope <= '9') {
          for (; *scope >= '0' && *scope <= '9'; ++scope)
            id = id * 10 + static_cast<uint32_t>(*scope - '0');
          if (*scope != '\0')
            id = 0;
        } else {
          auto index = internal::if_nametoindex_impl(scope);
          if (index)
            id = index.value();
        }
        if (id == 0) {
          --count;
          return 0;
        }
        out[count - 1].scope = id;
      }
      return 1;
    }
  }
  return 0;
}

// The names and addresses an administrator wrote down, which are looked at
// before anything is asked of a name server.
static int from_hosts(const char *name, int family, Address *out,
                      size_t capacity, size_t &count, char *canonical) {
  HostsFile hosts;
  if (!hosts.open())
    return 0;

  const size_t before = count;
  char line[512];
  while (hosts.next_line(line, sizeof(line))) {
    // An address, then the names it goes by, then whatever a comment says.
    cpp::string_view rest(line);
    cpp::string_view address = hosts.take_field(rest);
    if (address.empty())
      continue;

    bool matched = false;
    cpp::string_view official_name;
    for (cpp::string_view field = hosts.take_field(rest); !field.empty();
         field = hosts.take_field(rest)) {
      if (official_name.empty())
        official_name = field;
      char candidate[MAX_NAME + 1];
      if (field.size() > MAX_NAME)
        continue;
      inline_memcpy(candidate, field.data(), field.size());
      candidate[field.size()] = '\0';
      if (same_name(candidate, name)) {
        matched = true;
        break;
      }
    }
    if (!matched)
      continue;

    char text[64];
    if (address.size() >= sizeof(text))
      continue;
    inline_memcpy(text, address.data(), address.size());
    text[address.size()] = '\0';

    char official[MAX_NAME + 1];
    official[0] = '\0';
    if (!official_name.empty() && official_name.size() <= MAX_NAME) {
      inline_memcpy(official, official_name.data(), official_name.size());
      official[official_name.size()] = '\0';
    }

    unsigned char bytes[16];
    const size_t before_this_line = count;
    if ((family == AF_UNSPEC || family == AF_INET) &&
        read_numeric(AF_INET, text, bytes))
      add(out, capacity, count, AF_INET, bytes, 4);
    else if ((family == AF_UNSPEC || family == AF_INET6) &&
             read_numeric(AF_INET6, text, bytes))
      add(out, capacity, count, AF_INET6, bytes, 16);
    if (count != before_this_line)
      remember_canonical(canonical, official);
  }
  return static_cast<int>(count - before);
}

namespace {

// What one exchange with a name server needs to know.
struct Query {
  unsigned char message[MAX_MESSAGE];
  size_t length;
  uint16_t id;
  uint16_t type;
  bool answered;
};

} // anonymous namespace

// Asks every server in turn until one answers, and calls `callback` with each
// answer it gives. Returns what the server said.
template <typename F>
static Status ask(const ResolvConf &conf, Query &query, F callback) {
  for (size_t attempt = 0; attempt < conf.attempts; ++attempt) {
    for (size_t i = 0; i < conf.server_count; ++i) {
      unsigned char reply[MAX_MESSAGE];
      const size_t taken =
          ask_server(conf.servers[i], conf.timeout_seconds, query.message,
                     query.length, reply, sizeof(reply));
      if (taken == 0)
        continue;
      const Status status =
          for_each_answer(reply, taken, query.id, [&](const Record &record) {
            callback(reply, taken, record);
          });
      if (status != Status::Failed)
        return status;
    }
  }
  return Status::Failed;
}

// Asks the name servers for one kind of address.
static Status from_dns_one(const ResolvConf &conf, const char *name,
                           uint16_t type, int family, size_t size, Address *out,
                           size_t capacity, size_t &count, char *canonical) {
  uint16_t id = 0;
  if (!linux_syscalls::getrandom(&id, sizeof(id), 0).has_value())
    return Status::Failed;

  Query query;
  query.id = id;
  query.type = type;
  query.length = build_query(name, type, id, query.message, MAX_MESSAGE);
  if (query.length == 0)
    return Status::Failed;

  return ask(
      conf, query,
      [&](const unsigned char *message, ssize_t length, const Record &record) {
        // A server may answer with the name the one asked about
        // really stands for, which is the name to report back.
        if (record.type == TYPE_CNAME) {
          char real[MAX_NAME + 1];
          real[0] = '\0';
          if (read_name(message, static_cast<size_t>(length),
                        static_cast<size_t>(record.data - message), real,
                        sizeof(real)) != 0)
            remember_canonical(canonical, real);
          return;
        }
        if (record.type != type || record.length != size)
          return;
        add(out, capacity, count, family, record.data, size);
      });
}

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL
