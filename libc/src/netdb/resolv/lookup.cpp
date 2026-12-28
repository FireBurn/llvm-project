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
#include "hdr/types/socklen_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_addrinfo.h"
#include "hdr/types/struct_hostent.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "hdr/types/struct_sockaddr_in6.h"
#include "src/__support/CPP/span.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getrandom.h"
#include "src/__support/ctype_utils.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"
#include "src/__support/nss/dispatch.h"
#include "src/net/if/linux/if_nametoindex_impl.h"
#include "src/netdb/free_addresses.h"
#include "src/netdb/resolv/ask_server.h"
#include "src/netdb/resolv/dns_message.h"
#include "src/netdb/resolv/dns_proxy.h"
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
  query.length =
      build_query(name, type, CLASS_IN, id, query.message, MAX_MESSAGE);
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

// Writes the name an address is asked about under: the bytes backwards, one
// per label for a version four address and one per nibble for a version six
// one, under the domain set aside for the purpose.
static bool build_arpa_name(const unsigned char *bytes, int family, char *out,
                            size_t capacity) {
  constexpr char DIGITS[] = "0123456789abcdef";
  size_t at = 0;

  auto put = [&](const char *text, size_t length) {
    if (at + length >= capacity)
      return false;
    for (size_t i = 0; i < length; ++i)
      out[at++] = text[i];
    return true;
  };

  if (family == AF_INET) {
    for (int i = 3; i >= 0; --i) {
      unsigned value = bytes[i];
      char number[3];
      size_t length = 0;
      do {
        number[length++] = DIGITS[value % 10];
        value /= 10;
      } while (value != 0);
      for (size_t j = 0; j < length; ++j)
        if (!put(&number[length - 1 - j], 1))
          return false;
      if (!put(".", 1))
        return false;
    }
    return put("in-addr.arpa", 13);
  }

  if (family == AF_INET6) {
    for (int i = 15; i >= 0; --i) {
      const char low = DIGITS[bytes[i] & 0xF];
      const char high = DIGITS[(bytes[i] >> 4) & 0xF];
      if (!put(&low, 1) || !put(".", 1) || !put(&high, 1) || !put(".", 1))
        return false;
    }
    return put("ip6.arpa", 9);
  }

  return false;
}

// Looks for the address in /etc/hosts, and takes the first name on the line
// that carries it.
static bool name_from_hosts(const unsigned char *bytes, int family, char *out,
                            size_t capacity) {
  HostsFile hosts;
  if (!hosts.open())
    return false;

  const size_t size = family == AF_INET ? 4 : 16;
  char line[512];
  while (hosts.next_line(line, sizeof(line))) {
    cpp::string_view rest(line);
    cpp::string_view address = hosts.take_field(rest);
    if (address.empty() || address.size() > MAX_NAME)
      continue;

    char text[MAX_NAME + 1];
    inline_memcpy(text, address.data(), address.size());
    text[address.size()] = '\0';

    unsigned char parsed[16];
    if (!read_numeric(family, text, parsed))
      continue;
    bool same = true;
    for (size_t i = 0; i < size; ++i)
      if (parsed[i] != bytes[i]) {
        same = false;
        break;
      }
    if (!same)
      continue;

    cpp::string_view name = hosts.take_field(rest);
    if (name.empty() || name.size() >= capacity)
      continue;
    inline_memcpy(out, name.data(), name.size());
    out[name.size()] = '\0';
    return true;
  }
  return false;
}

static bool name_from_dns(const unsigned char *bytes, int family, char *out,
                          size_t capacity) {
  ResolvConf conf;
  if (!conf.read())
    return false;

  char arpa[MAX_NAME + 1];
  if (!build_arpa_name(bytes, family, arpa, sizeof(arpa)))
    return false;

  uint16_t id = 0;
  if (!linux_syscalls::getrandom(&id, sizeof(id), 0).has_value())
    return false;

  Query query;
  query.id = id;
  query.type = TYPE_PTR;
  query.length =
      build_query(arpa, TYPE_PTR, CLASS_IN, id, query.message, MAX_MESSAGE);
  if (query.length == 0)
    return false;

  bool found = false;
  ask(conf, query,
      [&](const unsigned char *message, ssize_t length, const Record &record) {
        if (found || record.type != TYPE_PTR)
          return;
        char name[MAX_NAME + 1];
        name[0] = '\0';
        if (read_name(message, static_cast<size_t>(length),
                      static_cast<size_t>(record.data - message), name,
                      sizeof(name)) == 0)
          return;
        size_t written = 0;
        while (name[written] != '\0')
          ++written;
        if (written >= capacity)
          return;
        inline_memcpy(out, name, written + 1);
        found = true;
      });
  return found;
}

namespace {

// The structure a module's gethostbyname4_r hands back, as glibc lays it out.
struct ModuleAddress {
  ModuleAddress *next;
  char *name;
  int family;
  uint32_t address[4];
  uint32_t scope;
};

} // anonymous namespace

// Calls a function of a module, which returns its status and takes a buffer and
// where to put an error number, again with a larger buffer while it says that
// the buffer is too small.
template <typename Function>
static nss::Status with_module_buffer(ScopedDynamicBuffer &buffer,
                                      Function function) {
  constexpr size_t LIMIT = 1 << 20;
  while (true) {
    if (buffer.capacity() == 0 && !buffer.grow())
      return nss::TRYAGAIN;
    int error = 0;
    const auto status =
        static_cast<nss::Status>(function(buffer.span(), &error));
    if (status != nss::TRYAGAIN || error != ERANGE ||
        buffer.capacity() >= LIMIT || !buffer.grow())
      return status;
  }
}

static void add_module_address(Address *out, size_t capacity, size_t &count,
                               int wanted, int family,
                               const unsigned char *bytes, uint32_t scope) {
  if (wanted != AF_UNSPEC && wanted != family)
    return;
  const size_t size = family == AF_INET ? 4 : 16;
  const size_t before = count;
  add(out, capacity, count, family, bytes, size);
  if (count != before)
    out[before].scope = scope;
}

// Asks a module for the addresses of a name, by gethostbyname4_r where it has
// one, and else by gethostbyname3_r for each family wanted.
static nss::Status from_module(void *fn, bool is_fallback, const char *name,
                               int family, Address *out, size_t capacity,
                               size_t &count, char *canonical) {
  ScopedDynamicBuffer buffer;
  int host_error = 0;
  int32_t ttl = 0;
  if (!is_fallback) {
    using Fn = int (*)(const char *, ModuleAddress **, char *, size_t, int *,
                       int *, int32_t *);
    ModuleAddress *list = nullptr;
    auto status =
        with_module_buffer(buffer, [&](cpp::span<char> room, int *error) {
          return reinterpret_cast<Fn>(fn)(name, &list, room.data(), room.size(),
                                          error, &host_error, &ttl);
        });
    if (status != nss::SUCCESS)
      return status;
    for (ModuleAddress *a = list; a != nullptr; a = a->next) {
      if (a->name != nullptr)
        remember_canonical(canonical, a->name);
      add_module_address(out, capacity, count, family, a->family,
                         reinterpret_cast<const unsigned char *>(a->address),
                         a->scope);
    }
    return count != 0 ? nss::SUCCESS : nss::NOTFOUND;
  }
  using Fn = int (*)(const char *, int, struct hostent *, char *, size_t, int *,
                     int *, int32_t *, char **);
  nss::Status result = nss::NOTFOUND;
  const int families[2] = {AF_INET6, AF_INET};
  for (int wanted : families) {
    if (family != AF_UNSPEC && family != wanted)
      continue;
    struct hostent host;
    char *canon = nullptr;
    auto status =
        with_module_buffer(buffer, [&](cpp::span<char> room, int *error) {
          return reinterpret_cast<Fn>(fn)(name, wanted, &host, room.data(),
                                          room.size(), error, &host_error, &ttl,
                                          &canon);
        });
    if (status != nss::SUCCESS) {
      if (status == nss::TRYAGAIN)
        result = nss::TRYAGAIN;
      continue;
    }
    remember_canonical(canonical, canon != nullptr ? canon : host.h_name);
    for (char **a = host.h_addr_list; a != nullptr && *a != nullptr; ++a)
      add_module_address(out, capacity, count, family, wanted,
                         reinterpret_cast<const unsigned char *>(*a), 0);
    result = nss::SUCCESS;
  }
  return result;
}

// The first name a module gives an address, by gethostbyaddr2_r or else
// gethostbyaddr_r.
static nss::Status name_from_module(void *fn, bool is_fallback,
                                    const unsigned char *bytes, int family,
                                    char *out, size_t capacity) {
  ScopedDynamicBuffer buffer;
  int host_error = 0;
  int32_t ttl = 0;
  struct hostent host;
  const size_t size = family == AF_INET ? 4 : 16;
  nss::Status status;
  if (!is_fallback) {
    using Fn = int (*)(const void *, socklen_t, int, struct hostent *, char *,
                       size_t, int *, int *, int32_t *);
    status = with_module_buffer(buffer, [&](cpp::span<char> room, int *error) {
      return reinterpret_cast<Fn>(fn)(bytes, static_cast<socklen_t>(size),
                                      family, &host, room.data(), room.size(),
                                      error, &host_error, &ttl);
    });
  } else {
    using Fn = int (*)(const void *, socklen_t, int, struct hostent *, char *,
                       size_t, int *, int *);
    status = with_module_buffer(buffer, [&](cpp::span<char> room, int *error) {
      return reinterpret_cast<Fn>(fn)(bytes, static_cast<socklen_t>(size),
                                      family, &host, room.data(), room.size(),
                                      error, &host_error);
    });
  }
  if (status != nss::SUCCESS || host.h_name == nullptr)
    return status == nss::SUCCESS ? nss::NOTFOUND : status;
  const size_t length = internal::string_length(host.h_name);
  if (length >= capacity)
    return nss::NOTFOUND;
  inline_memcpy(out, host.h_name, length + 1);
  return nss::SUCCESS;
}

bool lookup_address(const unsigned char *bytes, int family, char *out,
                    size_t capacity) {
  if (bytes == nullptr || out == nullptr || capacity == 0)
    return false;
  if (family != AF_INET && family != AF_INET6)
    return false;

  auto files = [&] {
    return name_from_hosts(bytes, family, out, capacity) ? nss::SUCCESS
                                                         : nss::NOTFOUND;
  };
  auto dns = [&] {
    return name_from_dns(bytes, family, out, capacity) ? nss::SUCCESS
                                                       : nss::NOTFOUND;
  };
  return nss::lookup_with_fallback(
             nss::HOSTS, "gethostbyaddr2_r", "gethostbyaddr_r", files, dns,
             [&](void *fn, bool is_fallback) {
               return name_from_module(fn, is_fallback, bytes, family, out,
                                       capacity);
             }) == nss::SUCCESS;
}

#ifdef LIBC_TARGET_OS_IS_ANDROID
// Android has no /etc/resolv.conf: netd knows the name servers of each network
// and does the asking.
static nss::Status from_proxy(const char *name, int family, int flags,
                              Address *out, size_t capacity, size_t &count,
                              char *canonical) {
  addrinfo hints = {};
  hints.ai_family = family;
  // One record for each address, rather than one for each kind of socket.
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = (flags & AI_ADDRCONFIG) | (canonical ? AI_CANONNAME : 0);
  addrinfo *list = nullptr;
  ErrorOr<int> status = ask_proxy(name, nullptr, &hints, 0, &list);
  if (!status) {
    // Only a system without the resolver is to ask the name servers itself.
    if (status.error() == ENOENT)
      return nss::UNAVAIL;
    // A process without access to the network is refused every time.
    if (status.error() == EACCES || status.error() == EPERM)
      return nss::NOTFOUND;
    return nss::TRYAGAIN;
  }
  if (*status == EAI_NODATA || *status == EAI_NONAME)
    return nss::NOTFOUND;
  if (*status != 0)
    return nss::TRYAGAIN;

  remember_canonical(canonical, list->ai_canonname);
  for (const addrinfo *entry = list; entry != nullptr && count < capacity;
       entry = entry->ai_next) {
    if (entry->ai_family == AF_INET) {
      const auto *v4 = reinterpret_cast<const sockaddr_in *>(entry->ai_addr);
      add(out, capacity, count, AF_INET,
          reinterpret_cast<const unsigned char *>(&v4->sin_addr), 4);
    } else {
      const auto *v6 = reinterpret_cast<const sockaddr_in6 *>(entry->ai_addr);
      add(out, capacity, count, AF_INET6,
          reinterpret_cast<const unsigned char *>(&v6->sin6_addr), 16);
      out[count - 1].scope = v6->sin6_scope_id;
    }
  }
  internal::free_addresses(list);
  return nss::SUCCESS;
}
#endif // LIBC_TARGET_OS_IS_ANDROID

int lookup_name(const char *name, int family, int flags, Address *out,
                size_t capacity, char *canonical) {
  if (out == nullptr || capacity == 0)
    return swap_eai_sign(EAI_SYSTEM);
  if (family != AF_UNSPEC && family != AF_INET && family != AF_INET6)
    return swap_eai_sign(EAI_FAMILY);

  size_t count = 0;
  if (canonical != nullptr)
    canonical[0] = '\0';

  // A name with no name in it means the machine this is running on, which
  // getaddrinfo's caller fills in for itself.
  if (name == nullptr || name[0] == '\0')
    return swap_eai_sign(EAI_NONAME);

  if (from_numeric(name, family, out, capacity, count) != 0)
    return static_cast<int>(count);
  // Where the caller said the name is written as an address, nothing else is
  // tried: there is nothing to look up.
  if ((flags & AI_NUMERICHOST) != 0)
    return swap_eai_sign(EAI_NONAME);

  auto files = [&] {
    return from_hosts(name, family, out, capacity, count, canonical) != 0
               ? nss::SUCCESS
               : nss::NOTFOUND;
  };
  // netd has already put its answer in the order to try it, by the routes the
  // network has.
  bool ordered = false;
  auto dns = [&] {
#ifdef LIBC_TARGET_OS_IS_ANDROID
    const nss::Status asked =
        from_proxy(name, family, flags, out, capacity, count, canonical);
    ordered = asked == nss::SUCCESS;
    if (asked != nss::UNAVAIL)
      return asked;
#endif
    ResolvConf conf;
    if (!conf.read())
      return nss::UNAVAIL;

    const size_t before = count;
    Status status = Status::NoName;
    // The version six addresses come first, which is the order a machine with
    // both should try them in.
    if (family == AF_UNSPEC || family == AF_INET6) {
      const Status one = from_dns_one(conf, name, TYPE_AAAA, AF_INET6, 16, out,
                                      capacity, count, canonical);
      if (one == Status::Ok)
        status = Status::Ok;
      else if (one == Status::Failed && status != Status::Ok)
        status = Status::Failed;
    }
    if (family == AF_UNSPEC || family == AF_INET) {
      const Status one = from_dns_one(conf, name, TYPE_A, AF_INET, 4, out,
                                      capacity, count, canonical);
      if (one == Status::Ok)
        status = Status::Ok;
      else if (one == Status::Failed && status != Status::Ok)
        status = Status::Failed;
    }
    if (count != before)
      return nss::SUCCESS;
    return status == Status::Failed ? nss::TRYAGAIN : nss::NOTFOUND;
  };
  const nss::Status result = nss::lookup_with_fallback(
      nss::HOSTS, "gethostbyname4_r", "gethostbyname3_r", files, dns,
      [&](void *fn, bool is_fallback) {
        return from_module(fn, is_fallback, name, family, out, capacity, count,
                           canonical);
      });

  if (count != 0) {
    if (!ordered)
      prefer_newer_addresses(out, count);
    return static_cast<int>(count);
  }
  return swap_eai_sign(result == nss::TRYAGAIN ? EAI_AGAIN : EAI_NONAME);
}

void prefer_newer_addresses(Address *out, size_t count) {
  // A machine with both kinds tries the newer one first, which is what the
  // rules for choosing between them come down to in the ordinary case. The
  // order within each kind is left as it was, since that is the order the
  // answer gave and it carries what the server wanted.
  size_t next = 0;
  for (size_t pass = 0; pass < 2; ++pass) {
    const int wanted = pass == 0 ? AF_INET6 : AF_INET;
    for (size_t i = next; i < count; ++i) {
      if (out[i].family != wanted)
        continue;
      if (i != next) {
        const Address moved = out[i];
        for (size_t j = i; j > next; --j)
          out[j] = out[j - 1];
        out[next] = moved;
      }
      ++next;
    }
  }
}

} // namespace resolv
} // namespace LIBC_NAMESPACE_DECL
