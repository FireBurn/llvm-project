//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Reading and writing Ethernet addresses
///
//===----------------------------------------------------------------------===//

#include "src/netinet/ether/ethers.h"

#include "include/llvm-libc-macros/net-ethernet-macros.h"

#include "src/__support/CPP/optional.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/macros/config.h"
#include "src/netdb/resolv/file_lines.h"
#include "src/netinet/ether/ether_utils.h"
#include "src/string/memory_utils/inline_memcpy.h"

namespace LIBC_NAMESPACE_DECL {
namespace ether {

static constexpr const char *DEFAULT_ETHERS_PATH = "/etc/ethers";

static const char *ethers_path = DEFAULT_ETHERS_PATH;

// The name of a machine can be as long as any host name.
static constexpr size_t NAME_SIZE = 256;

bool from_line(const char *line, struct ether_addr *addr, char *hostname) {
  char copy[NAME_SIZE + TEXT_SIZE + 2];
  size_t length = 0;
  while (line[length] != '\0' && length + 1 < sizeof(copy)) {
    copy[length] = line[length];
    ++length;
  }
  copy[length] = '\0';
  resolv::drop_comment(copy);

  cpp::string_view rest(copy);
  cpp::string_view text = resolv::next_field(rest);
  cpp::optional<struct ether_addr> parsed = net::ether_aton(text);
  if (!parsed)
    return false;

  cpp::string_view name = resolv::next_field(rest);
  if (name.empty() || name.size() >= NAME_SIZE)
    return false;

  *addr = *parsed;
  inline_memcpy(hostname, name.data(), name.size());
  hostname[name.size()] = '\0';
  return true;
}

// Walks the database, handing each line that holds an entry to |matches|.
template <typename Match>
static bool scan(struct ether_addr *addr, char *hostname, Match matches) {
  resolv::FileLines lines;
  if (!lines.open(ethers_path))
    return false;

  char line[NAME_SIZE + TEXT_SIZE + 2];
  bool found = false;
  while (lines.next_line(line, sizeof(line))) {
    struct ether_addr entry;
    char name[NAME_SIZE];
    if (!from_line(line, &entry, name))
      continue;
    if (!matches(entry, name))
      continue;
    *addr = entry;
    size_t i = 0;
    for (; name[i] != '\0'; ++i)
      hostname[i] = name[i];
    hostname[i] = '\0';
    found = true;
    break;
  }

  lines.close_file();
  return found;
}

static bool same(const struct ether_addr &a, const struct ether_addr &b) {
  for (size_t i = 0; i < ETHER_ADDR_LEN; ++i)
    if (a.ether_addr_octet[i] != b.ether_addr_octet[i])
      return false;
  return true;
}

void TESTONLY_set_ethers_path(const char *path) {
  ethers_path = path != nullptr ? path : DEFAULT_ETHERS_PATH;
}

bool find_by_addr(const struct ether_addr *addr, char *hostname) {
  if (addr == nullptr || hostname == nullptr)
    return false;
  struct ether_addr wanted = *addr;
  struct ether_addr found;
  return scan(&found, hostname,
              [&wanted](const struct ether_addr &entry, const char *) {
                return same(entry, wanted);
              });
}

bool find_by_name(const char *hostname, struct ether_addr *addr) {
  if (hostname == nullptr || addr == nullptr)
    return false;
  char name[NAME_SIZE];
  return scan(addr, name, [hostname](const struct ether_addr &, const char *n) {
    size_t i = 0;
    for (; hostname[i] != '\0' && n[i] != '\0'; ++i)
      if (hostname[i] != n[i])
        return false;
    return hostname[i] == '\0' && n[i] == '\0';
  });
}

} // namespace ether
} // namespace LIBC_NAMESPACE_DECL
