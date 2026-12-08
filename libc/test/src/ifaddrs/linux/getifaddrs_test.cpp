//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for getifaddrs and freeifaddrs.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_resource_macros.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/types/sa_family_t.h"
#include "hdr/types/struct_ifaddrs.h"
#include "hdr/types/struct_rlimit.h"
#include "hdr/types/struct_sockaddr.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "hdr/types/struct_sockaddr_in6.h"
#include "src/__support/CPP/scope.h"
#include "src/__support/CPP/span.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/CPP/tuple.h"
#include "src/__support/error_or.h"
#include "src/__support/net/linux/netlink.h"
#include "src/ifaddrs/freeifaddrs.h"
#include "src/ifaddrs/getifaddrs.h"
#include "src/ifaddrs/linux/getifaddrs_impl.h"
#include "src/sys/resource/getrlimit.h"
#include "src/sys/resource/setrlimit.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/ErrnoSetterMatcher.h"
#include "test/UnitTest/Test.h"
#include "test/src/__support/net/linux/netlink_test_support.h"

#include <linux/if_link.h>
#include <linux/if_packet.h>
#include <linux/netdevice.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

using namespace LIBC_NAMESPACE::testing::ErrnoSetterMatcher;
using LIBC_NAMESPACE::Error;
using LIBC_NAMESPACE::cpp::get;
using LIBC_NAMESPACE::cpp::span;
using LIBC_NAMESPACE::cpp::string_view;
using LIBC_NAMESPACE::net::MAX_DUMP_ATTEMPTS;
using LIBC_NAMESPACE::net::detail::SockAddrLL;
using LIBC_NAMESPACE::testing::AttrBytes;
using LIBC_NAMESPACE::testing::AttrString;
using LIBC_NAMESPACE::testing::build_generic_nlmsg_packet;
using LIBC_NAMESPACE::testing::build_nlmsg_done_packet;
using LIBC_NAMESPACE::testing::build_nlmsg_packet;
using LIBC_NAMESPACE::testing::FakeNetworkSyscallPolicy;
using LIBC_NAMESPACE::testing::FakeNetworkSyscallPolicyData;
using LIBC_NAMESPACE::testing::mark_interrupted;

namespace {

// Hardware types (ARPHRD_*) and interface flags (IFF_*). We just check that
// these get passed through, so their meaning is not important.
constexpr unsigned short HW_TYPE_ETHER = 1;
constexpr unsigned short HW_TYPE_INFINIBAND = 32;
constexpr unsigned short HW_TYPE_NONE = 65534;
constexpr unsigned int FLAGS_ETH = 0x11043;
constexpr unsigned int FLAGS_LO = 0x10049;
constexpr unsigned int FLAGS_WG = 0x91;

using AttrName = AttrString<IFLA_IFNAME>;
using AttrAddress = AttrBytes<IFLA_ADDRESS>;
using AttrBroadcast = AttrBytes<IFLA_BROADCAST>;
using AttrIfaAddress = AttrBytes<IFA_ADDRESS>;
using AttrIfaLocal = AttrBytes<IFA_LOCAL>;
using AttrIfaBroadcast = AttrBytes<IFA_BROADCAST>;
using AttrIfaLabel = AttrString<IFA_LABEL>;

constexpr uint8_t ETH0_ADDR[] = {0x02, 0x42, 0xac, 0x11, 0x00, 0x02};
constexpr uint8_t ETH_BROADCAST[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
constexpr uint8_t LO_ADDR[] = {0, 0, 0, 0, 0, 0};

struct LlvmLibcGetIfAddrsTest
    : public LIBC_NAMESPACE::testing::ErrnoCheckingTest {
  static constexpr int FAKE_SOCKET = 47;
  static FakeNetworkSyscallPolicyData policy_data;
  using Policy = FakeNetworkSyscallPolicy<&policy_data>;

  void SetUp() override {
    ErrnoCheckingTest::SetUp();
    policy_data = {};
  }
};

struct LlvmLibcGetIfAddrsSocketTest : public LlvmLibcGetIfAddrsTest {
  void SetUp() override {
    LlvmLibcGetIfAddrsTest::SetUp();
    policy_data.socket_results.push_back(FAKE_SOCKET);
  }

  void TearDown() override {
    ASSERT_EQ(policy_data.socket_calls.size(), size_t(1));
    ASSERT_EQ(get<0>(policy_data.socket_calls[0]), AF_NETLINK);
    ASSERT_EQ(get<1>(policy_data.socket_calls[0]), SOCK_RAW | SOCK_CLOEXEC);
    ASSERT_EQ(get<2>(policy_data.socket_calls[0]), NETLINK_ROUTE);

    ASSERT_EQ(policy_data.close_calls.size(), size_t(1));
    ASSERT_EQ(policy_data.close_calls[0], FAKE_SOCKET);
    ASSERT_TRUE(policy_data.sendto_results.empty());
    ASSERT_TRUE(policy_data.recv_results.empty());
    LlvmLibcGetIfAddrsTest::TearDown();
  }

  /// Checks that we sent the given dump requests, in this order.
  void validate_requests(span<const uint16_t> types) {
    constexpr size_t LINK_REQUEST_LEN =
        static_cast<size_t>(NLMSG_LENGTH(sizeof(ifinfomsg)));
    constexpr size_t ADDR_REQUEST_LEN =
        static_cast<size_t>(NLMSG_LENGTH(sizeof(ifaddrmsg)));
    ASSERT_EQ(policy_data.sendto_calls.size(), types.size());
    size_t offset = 0;
    for (size_t i = 0; i < types.size(); ++i) {
      ASSERT_EQ(get<0>(policy_data.sendto_calls[i]), FAKE_SOCKET);
      size_t request_len =
          types[i] == RTM_GETLINK ? LINK_REQUEST_LEN : ADDR_REQUEST_LEN;
      ASSERT_LE(offset + request_len, policy_data.sendto_data.size());
      auto *nlh = reinterpret_cast<struct nlmsghdr *>(
          policy_data.sendto_data.data() + offset);
      ASSERT_EQ(nlh->nlmsg_len, static_cast<uint32_t>(request_len));
      ASSERT_EQ(nlh->nlmsg_type, types[i]);
      ASSERT_EQ(nlh->nlmsg_flags,
                static_cast<uint16_t>(NLM_F_REQUEST | NLM_F_DUMP));
      // ifi_family and ifa_family are both the first byte of the payload.
      ASSERT_EQ(*static_cast<unsigned char *>(NLMSG_DATA(nlh)),
                static_cast<unsigned char>(AF_UNSPEC));
      offset += request_len;
    }
    ASSERT_EQ(offset, policy_data.sendto_data.size());
  }

  /// Checks that we sent the expected number of RTM_GETLINK requests, and
  /// nothing else.
  void validate_link_requests(size_t num_requests = 1) {
    uint16_t types[MAX_DUMP_ATTEMPTS];
    ASSERT_LE(num_requests, MAX_DUMP_ATTEMPTS);
    for (size_t i = 0; i < num_requests; ++i)
      types[i] = RTM_GETLINK;
    validate_requests(span<const uint16_t>(types, num_requests));
  }

  /// Checks that we sent one RTM_GETLINK request and then one RTM_GETADDR.
  void validate_link_and_addr_requests() {
    constexpr uint16_t TYPES[] = {RTM_GETLINK, RTM_GETADDR};
    validate_requests(TYPES);
  }

  /// Answers the RTM_GETADDR request with an empty dump.
  void push_no_addresses() {
    alignas(struct nlmsghdr) static uint8_t done_buf[64];
    size_t len = build_nlmsg_done_packet(done_buf);
    policy_data.recv_results.push_back(span<const uint8_t>(done_buf, len));
  }
};

} // namespace

FakeNetworkSyscallPolicyData LlvmLibcGetIfAddrsTest::policy_data;

template <typename... Attrs>
static size_t build_addr_packet(uint8_t *buf, unsigned char family,
                                unsigned char prefixlen, unsigned int index,
                                const Attrs &...attrs) {
  struct ifaddrmsg ifa = {};
  ifa.ifa_family = family;
  ifa.ifa_prefixlen = prefixlen;
  ifa.ifa_index = index;
  return build_nlmsg_packet(buf, RTM_NEWADDR, ifa, attrs...);
}

/// Returns the address bytes of an AF_INET or AF_INET6 address.
static string_view get_ip_address(const struct sockaddr *addr) {
  if (addr->sa_family == AF_INET) {
    auto *in = reinterpret_cast<const struct sockaddr_in *>(addr);
    return string_view(reinterpret_cast<const char *>(&in->sin_addr),
                       sizeof(in->sin_addr));
  }
  auto *in6 = reinterpret_cast<const struct sockaddr_in6 *>(addr);
  return string_view(reinterpret_cast<const char *>(&in6->sin6_addr),
                     sizeof(in6->sin6_addr));
}

template <typename... Attrs>
static size_t build_link_packet(uint8_t *buf, int index, unsigned int flags,
                                unsigned short type, const Attrs &...attrs) {
  struct ifinfomsg ifm = {};
  ifm.ifi_family = AF_UNSPEC;
  ifm.ifi_type = type;
  ifm.ifi_index = index;
  ifm.ifi_flags = flags;
  return build_nlmsg_packet(buf, RTM_NEWLINK, ifm, attrs...);
}

static string_view as_string_view(span<const uint8_t> bytes) {
  return string_view(reinterpret_cast<const char *>(bytes.data()),
                     bytes.size());
}

/// Returns the hardware address stored in an AF_PACKET address.
static string_view get_link_address(const struct sockaddr *addr) {
  auto *ll = reinterpret_cast<const SockAddrLL *>(addr);
  return string_view(reinterpret_cast<const char *>(ll->sll_addr),
                     ll->sll_halen);
}

TEST_F(LlvmLibcGetIfAddrsTest, SocketCreationFailure) {
  policy_data.socket_results.push_back(Error(EMFILE));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_FALSE(res.has_value());
  ASSERT_EQ(res.error(), EMFILE);
  ASSERT_EQ(policy_data.close_calls.size(), size_t(0));
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, SendFailure) {
  policy_data.sendto_results.push_back(Error(ENOBUFS));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_FALSE(res.has_value());
  ASSERT_EQ(res.error(), ENOBUFS);
  validate_link_requests();
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, RecvFailure) {
  policy_data.recv_results.push_back(Error(EINTR));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_FALSE(res.has_value());
  ASSERT_EQ(res.error(), EINTR);
  validate_link_requests();
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, CloseFailure) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[1024];
  size_t len =
      build_link_packet(pkt_buf, 1, FLAGS_LO, HW_TYPE_ETHER, AttrName{"lo"});
  len += build_nlmsg_done_packet(pkt_buf + len);
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));
  push_no_addresses();
  policy_data.close_results.push_back(Error(EIO));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_FALSE(res.has_value());
  ASSERT_EQ(res.error(), EIO);
  validate_link_and_addr_requests();
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, NoInterfaces) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[128];
  size_t len = build_nlmsg_done_packet(pkt_buf);
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  ASSERT_EQ(*res, static_cast<struct ifaddrs *>(nullptr));
  validate_link_and_addr_requests();
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, SingleInterface) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[1024];
  size_t len =
      build_link_packet(pkt_buf, 2, FLAGS_ETH, HW_TYPE_ETHER, AttrName{"eth0"},
                        AttrAddress{ETH0_ADDR}, AttrBroadcast{ETH_BROADCAST});
  len += build_nlmsg_done_packet(pkt_buf + len);
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));

  ASSERT_STREQ(list->ifa_name, "eth0");
  ASSERT_EQ(list->ifa_flags, FLAGS_ETH);
  ASSERT_NE(list->ifa_addr, static_cast<struct sockaddr *>(nullptr));
  auto *ll = reinterpret_cast<struct sockaddr_ll *>(list->ifa_addr);
  ASSERT_EQ(ll->sll_family, static_cast<unsigned short>(AF_PACKET));
  ASSERT_EQ(ll->sll_ifindex, 2);
  ASSERT_EQ(ll->sll_hatype, HW_TYPE_ETHER);
  ASSERT_EQ(get_link_address(list->ifa_addr), as_string_view(ETH0_ADDR));
  ASSERT_EQ(list->ifa_netmask, static_cast<struct sockaddr *>(nullptr));
  ASSERT_NE(list->ifa_broadaddr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(list->ifa_broadaddr->sa_family,
            static_cast<sa_family_t>(AF_PACKET));
  ASSERT_EQ(get_link_address(list->ifa_broadaddr),
            as_string_view(ETH_BROADCAST));
  ASSERT_EQ(list->ifa_data, static_cast<void *>(nullptr));
  ASSERT_EQ(list->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, MultipleInterfaces) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[2048];
  size_t len1 =
      build_link_packet(pkt_buf, 1, FLAGS_LO, HW_TYPE_ETHER, AttrName{"lo"},
                        AttrAddress{LO_ADDR}, AttrBroadcast{LO_ADDR});
  len1 += build_link_packet(pkt_buf + len1, 2, FLAGS_ETH, HW_TYPE_ETHER,
                            AttrName{"eth0"}, AttrAddress{ETH0_ADDR},
                            AttrBroadcast{ETH_BROADCAST});
  // Interfaces without a hardware address (e.g. wireguard) don't get the
  // address attributes.
  size_t len2 = build_link_packet(pkt_buf + len1, 3, FLAGS_WG, HW_TYPE_NONE,
                                  AttrName{"wg0"});
  len2 += build_nlmsg_done_packet(pkt_buf + len1 + len2);

  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len1));
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf + len1, len2));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;

  struct ifaddrs *ifa = list;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "lo");
  ASSERT_EQ(ifa->ifa_flags, FLAGS_LO);
  ASSERT_NE(ifa->ifa_addr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(get_link_address(ifa->ifa_addr), as_string_view(LO_ADDR));

  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "eth0");
  ASSERT_EQ(ifa->ifa_flags, FLAGS_ETH);
  ASSERT_NE(ifa->ifa_addr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(get_link_address(ifa->ifa_addr), as_string_view(ETH0_ADDR));

  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "wg0");
  ASSERT_EQ(ifa->ifa_flags, FLAGS_WG);
  ASSERT_EQ(ifa->ifa_addr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(ifa->ifa_broadaddr, static_cast<struct sockaddr *>(nullptr));

  ASSERT_EQ(ifa->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  ASSERT_EQ(policy_data.recv_calls.size(), size_t(3));
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, LongHardwareAddresses) {
  // SockAddrLL has room for up to MAX_ADDR_LEN (32) bytes (covering e.g.
  // 20-byte InfiniBand addresses), which doesn't fit into sockaddr_ll. Anything
  // longer is ignored.
  uint8_t max_addr[MAX_ADDR_LEN];
  uint8_t too_long_addr[MAX_ADDR_LEN + 1];
  for (size_t i = 0; i < sizeof(too_long_addr); ++i) {
    too_long_addr[i] = static_cast<uint8_t>(i);
    if (i < sizeof(max_addr))
      max_addr[i] = static_cast<uint8_t>(0x80 + i);
  }
  alignas(struct nlmsghdr) uint8_t pkt_buf[1024];
  size_t len = build_link_packet(pkt_buf, 4, FLAGS_ETH, HW_TYPE_INFINIBAND,
                                 AttrName{"ib0"}, AttrAddress{max_addr},
                                 AttrBroadcast{too_long_addr});
  len += build_nlmsg_done_packet(pkt_buf + len);
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));

  ASSERT_STREQ(list->ifa_name, "ib0");
  ASSERT_NE(list->ifa_addr, static_cast<struct sockaddr *>(nullptr));
  auto *ll = reinterpret_cast<const SockAddrLL *>(list->ifa_addr);
  ASSERT_EQ(ll->sll_hatype, HW_TYPE_INFINIBAND);
  ASSERT_EQ(get_link_address(list->ifa_addr), as_string_view(max_addr));
  ASSERT_EQ(list->ifa_broadaddr, static_cast<struct sockaddr *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, InterfaceWithoutName) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[1024];
  size_t len = build_link_packet(pkt_buf, 1, FLAGS_ETH, HW_TYPE_ETHER,
                                 AttrAddress{ETH0_ADDR});
  len += build_link_packet(pkt_buf + len, 2, FLAGS_ETH, HW_TYPE_ETHER,
                           AttrName{"eth1"});
  len += build_nlmsg_done_packet(pkt_buf + len);
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(list->ifa_name, "eth1");
  ASSERT_EQ(list->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, TruncatedIfInfoMsgPacket) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[1024];
  size_t len = build_generic_nlmsg_packet(pkt_buf, RTM_NEWLINK);
  len += build_link_packet(pkt_buf + len, 2, FLAGS_ETH, HW_TYPE_ETHER,
                           AttrName{"eth0"});
  len += build_nlmsg_done_packet(pkt_buf + len);
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(list->ifa_name, "eth0");
  ASSERT_EQ(list->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, InterruptedDump) {
  alignas(struct nlmsghdr) uint8_t pkt_buf1[1024];
  size_t len1 = build_link_packet(pkt_buf1, 2, FLAGS_ETH, HW_TYPE_ETHER,
                                  AttrName{"old0"});
  mark_interrupted(pkt_buf1);
  len1 += build_nlmsg_done_packet(pkt_buf1 + len1);
  alignas(struct nlmsghdr) uint8_t pkt_buf2[1024];
  size_t len2 = build_link_packet(pkt_buf2, 3, FLAGS_ETH, HW_TYPE_ETHER,
                                  AttrName{"new0"});
  len2 += build_nlmsg_done_packet(pkt_buf2 + len2);

  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf1, len1));
  policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf2, len2));
  push_no_addresses();

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(list->ifa_name, "new0");
  ASSERT_EQ(list->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  constexpr uint16_t TYPES[] = {RTM_GETLINK, RTM_GETLINK, RTM_GETADDR};
  validate_requests(TYPES);
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, TooManyInterruptions) {
  alignas(struct nlmsghdr) uint8_t pkt_buf[1024];
  size_t len =
      build_link_packet(pkt_buf, 1, FLAGS_LO, HW_TYPE_ETHER, AttrName{"lo"});
  mark_interrupted(pkt_buf);
  len += build_nlmsg_done_packet(pkt_buf + len);
  for (size_t i = 0; i < MAX_DUMP_ATTEMPTS; ++i)
    policy_data.recv_results.push_back(span<const uint8_t>(pkt_buf, len));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_FALSE(res.has_value());
  ASSERT_EQ(res.error(), EAGAIN);
  validate_link_requests(MAX_DUMP_ATTEMPTS);
}

constexpr uint8_t LO_INET[] = {127, 0, 0, 1};
constexpr uint8_t LO_NETMASK[] = {255, 0, 0, 0};
constexpr uint8_t ETH0_INET[] = {192, 168, 1, 2};
constexpr uint8_t ETH0_INET_BROADCAST[] = {192, 168, 15, 255};
constexpr uint8_t ETH0_NETMASK[] = {255, 255, 240, 0};
constexpr uint8_t ETH0_LINK_LOCAL[] = {0xfe, 0x80, 0, 0, 0, 0, 0, 0,
                                       0,    0,    0, 0, 0, 0, 0, 1};
constexpr uint8_t ETH0_GLOBAL[] = {0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0,
                                   0,    0,    0,    0,    0, 0, 0, 1};
constexpr uint8_t NETMASK_64[] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0};
constexpr uint8_t NETMASK_128[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
                                   0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
                                   0xff, 0xff, 0xff, 0xff};

TEST_F(LlvmLibcGetIfAddrsSocketTest, Addresses) {
  alignas(struct nlmsghdr) uint8_t link_buf[1024];
  size_t link_len =
      build_link_packet(link_buf, 1, FLAGS_LO, HW_TYPE_ETHER, AttrName{"lo"});
  link_len +=
      build_link_packet(link_buf + link_len, 2, FLAGS_ETH, HW_TYPE_ETHER,
                        AttrName{"eth0"}, AttrAddress{ETH0_ADDR});
  link_len += build_nlmsg_done_packet(link_buf + link_len);

  alignas(struct nlmsghdr) uint8_t addr_buf[2048];
  size_t addr_len =
      build_addr_packet(addr_buf, AF_INET, 8, 1, AttrIfaAddress{LO_INET},
                        AttrIfaLocal{LO_INET}, AttrIfaLabel{"lo"});
  // An alias, which carries a label of its own.
  addr_len += build_addr_packet(
      addr_buf + addr_len, AF_INET, 20, 2, AttrIfaAddress{ETH0_INET},
      AttrIfaLocal{ETH0_INET}, AttrIfaBroadcast{ETH0_INET_BROADCAST},
      AttrIfaLabel{"eth0:1"});
  addr_len += build_addr_packet(addr_buf + addr_len, AF_INET6, 64, 2,
                                AttrIfaAddress{ETH0_LINK_LOCAL});
  addr_len += build_addr_packet(addr_buf + addr_len, AF_INET6, 128, 2,
                                AttrIfaAddress{ETH0_GLOBAL});
  addr_len += build_nlmsg_done_packet(addr_buf + addr_len);

  policy_data.recv_results.push_back(span<const uint8_t>(link_buf, link_len));
  policy_data.recv_results.push_back(span<const uint8_t>(addr_buf, addr_len));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;

  // The links come first.
  struct ifaddrs *ifa = list;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "lo");
  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "eth0");

  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "lo");
  ASSERT_EQ(ifa->ifa_flags, FLAGS_LO);
  ASSERT_NE(ifa->ifa_addr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(ifa->ifa_addr->sa_family, static_cast<sa_family_t>(AF_INET));
  ASSERT_EQ(get_ip_address(ifa->ifa_addr), as_string_view(LO_INET));
  ASSERT_NE(ifa->ifa_netmask, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(ifa->ifa_netmask->sa_family, static_cast<sa_family_t>(AF_INET));
  ASSERT_EQ(get_ip_address(ifa->ifa_netmask), as_string_view(LO_NETMASK));
  ASSERT_EQ(ifa->ifa_broadaddr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(ifa->ifa_data, static_cast<void *>(nullptr));

  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "eth0:1");
  ASSERT_EQ(ifa->ifa_flags, FLAGS_ETH);
  ASSERT_EQ(get_ip_address(ifa->ifa_addr), as_string_view(ETH0_INET));
  ASSERT_EQ(get_ip_address(ifa->ifa_netmask), as_string_view(ETH0_NETMASK));
  ASSERT_NE(ifa->ifa_broadaddr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(ifa->ifa_broadaddr->sa_family, static_cast<sa_family_t>(AF_INET));
  ASSERT_EQ(get_ip_address(ifa->ifa_broadaddr),
            as_string_view(ETH0_INET_BROADCAST));

  // A link-local address is scoped to its link.
  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "eth0");
  ASSERT_EQ(ifa->ifa_addr->sa_family, static_cast<sa_family_t>(AF_INET6));
  ASSERT_EQ(get_ip_address(ifa->ifa_addr), as_string_view(ETH0_LINK_LOCAL));
  auto *in6 = reinterpret_cast<const struct sockaddr_in6 *>(ifa->ifa_addr);
  ASSERT_EQ(in6->sin6_scope_id, uint32_t(2));
  ASSERT_EQ(ifa->ifa_netmask->sa_family, static_cast<sa_family_t>(AF_INET6));
  ASSERT_EQ(get_ip_address(ifa->ifa_netmask), as_string_view(NETMASK_64));
  ASSERT_EQ(ifa->ifa_broadaddr, static_cast<struct sockaddr *>(nullptr));

  ifa = ifa->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "eth0");
  ASSERT_EQ(get_ip_address(ifa->ifa_addr), as_string_view(ETH0_GLOBAL));
  in6 = reinterpret_cast<const struct sockaddr_in6 *>(ifa->ifa_addr);
  ASSERT_EQ(in6->sin6_scope_id, uint32_t(0));
  ASSERT_EQ(get_ip_address(ifa->ifa_netmask), as_string_view(NETMASK_128));

  ASSERT_EQ(ifa->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, PointToPointAddress) {
  constexpr uint8_t NEAR_END[] = {10, 0, 0, 1};
  constexpr uint8_t FAR_END[] = {10, 0, 0, 2};
  alignas(struct nlmsghdr) uint8_t link_buf[1024];
  size_t link_len =
      build_link_packet(link_buf, 3, FLAGS_WG, HW_TYPE_NONE, AttrName{"tun0"});
  link_len += build_nlmsg_done_packet(link_buf + link_len);
  alignas(struct nlmsghdr) uint8_t addr_buf[1024];
  size_t addr_len =
      build_addr_packet(addr_buf, AF_INET, 32, 3, AttrIfaAddress{FAR_END},
                        AttrIfaLocal{NEAR_END});
  addr_len += build_nlmsg_done_packet(addr_buf + addr_len);
  policy_data.recv_results.push_back(span<const uint8_t>(link_buf, link_len));
  policy_data.recv_results.push_back(span<const uint8_t>(addr_buf, addr_len));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));
  struct ifaddrs *ifa = list->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(ifa->ifa_name, "tun0");
  // The interface's own address is the near end, and the far end is the
  // destination.
  ASSERT_EQ(get_ip_address(ifa->ifa_addr), as_string_view(NEAR_END));
  ASSERT_NE(ifa->ifa_dstaddr, static_cast<struct sockaddr *>(nullptr));
  ASSERT_EQ(get_ip_address(ifa->ifa_dstaddr), as_string_view(FAR_END));
  ASSERT_EQ(ifa->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, UnusableAddresses) {
  constexpr uint8_t SHORT_ADDRESS[] = {10, 0, 0};
  alignas(struct nlmsghdr) uint8_t link_buf[1024];
  size_t link_len = build_link_packet(link_buf, 2, FLAGS_ETH, HW_TYPE_ETHER,
                                      AttrName{"eth0"});
  link_len += build_nlmsg_done_packet(link_buf + link_len);
  alignas(struct nlmsghdr) uint8_t addr_buf[1024];
  // A truncated header, an index with no link, a family that is not IP, an
  // address of the wrong size, and no address at all.
  size_t addr_len = build_generic_nlmsg_packet(addr_buf, RTM_NEWADDR);
  addr_len += build_addr_packet(addr_buf + addr_len, AF_INET, 8, 9,
                                AttrIfaAddress{LO_INET});
  addr_len += build_addr_packet(addr_buf + addr_len, AF_PACKET, 8, 2,
                                AttrIfaAddress{LO_INET});
  addr_len += build_addr_packet(addr_buf + addr_len, AF_INET, 8, 2,
                                AttrIfaAddress{SHORT_ADDRESS});
  addr_len += build_addr_packet(addr_buf + addr_len, AF_INET6, 64, 2,
                                AttrIfaLabel{"eth0"});
  addr_len += build_nlmsg_done_packet(addr_buf + addr_len);
  policy_data.recv_results.push_back(span<const uint8_t>(link_buf, link_len));
  policy_data.recv_results.push_back(span<const uint8_t>(addr_buf, addr_len));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_STREQ(list->ifa_name, "eth0");
  ASSERT_EQ(list->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  validate_link_and_addr_requests();
  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsSocketTest, InterruptedAddressDump) {
  alignas(struct nlmsghdr) uint8_t link_buf[1024];
  size_t link_len = build_link_packet(link_buf, 2, FLAGS_ETH, HW_TYPE_ETHER,
                                      AttrName{"eth0"});
  link_len += build_nlmsg_done_packet(link_buf + link_len);
  alignas(struct nlmsghdr) uint8_t old_buf[1024];
  size_t old_len = build_addr_packet(old_buf, AF_INET, 24, 2,
                                     AttrIfaAddress{ETH0_INET_BROADCAST});
  mark_interrupted(old_buf);
  old_len += build_nlmsg_done_packet(old_buf + old_len);
  alignas(struct nlmsghdr) uint8_t new_buf[1024];
  size_t new_len =
      build_addr_packet(new_buf, AF_INET, 24, 2, AttrIfaAddress{ETH0_INET});
  new_len += build_nlmsg_done_packet(new_buf + new_len);

  policy_data.recv_results.push_back(span<const uint8_t>(link_buf, link_len));
  policy_data.recv_results.push_back(span<const uint8_t>(old_buf, old_len));
  policy_data.recv_results.push_back(span<const uint8_t>(link_buf, link_len));
  policy_data.recv_results.push_back(span<const uint8_t>(new_buf, new_len));

  auto res = LIBC_NAMESPACE::net::getifaddrs<Policy>();
  ASSERT_TRUE(res.has_value());
  struct ifaddrs *list = *res;
  ASSERT_NE(list, static_cast<struct ifaddrs *>(nullptr));
  struct ifaddrs *ifa = list->ifa_next;
  ASSERT_NE(ifa, static_cast<struct ifaddrs *>(nullptr));
  ASSERT_EQ(get_ip_address(ifa->ifa_addr), as_string_view(ETH0_INET));
  ASSERT_EQ(ifa->ifa_next, static_cast<struct ifaddrs *>(nullptr));

  // Both dumps are repeated, since the links may have changed as well.
  constexpr uint16_t TYPES[] = {RTM_GETLINK, RTM_GETADDR, RTM_GETLINK,
                                RTM_GETADDR};
  validate_requests(TYPES);
  LIBC_NAMESPACE::freeifaddrs(list);
}

using LlvmLibcGetIfAddrsLiveTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;

TEST_F(LlvmLibcGetIfAddrsLiveTest, LiveOSIntegration) {
  struct ifaddrs *list = nullptr;
  ASSERT_THAT(LIBC_NAMESPACE::getifaddrs(&list), Succeeds(0));

  bool found_lo = false;
  for (struct ifaddrs *ifa = list; ifa; ifa = ifa->ifa_next) {
    ASSERT_NE(ifa->ifa_name, static_cast<char *>(nullptr));
    if (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_PACKET &&
        string_view(ifa->ifa_name) == "lo")
      found_lo = true;
  }
  // Every network namespace has a loopback interface.
  ASSERT_TRUE(found_lo);

  LIBC_NAMESPACE::freeifaddrs(list);
}

TEST_F(LlvmLibcGetIfAddrsLiveTest, EntrypointFailure) {
  struct rlimit orig_limits;
  ASSERT_THAT(LIBC_NAMESPACE::getrlimit(RLIMIT_NOFILE, &orig_limits),
              Succeeds(0));
  LIBC_NAMESPACE::cpp::scope_exit restore_limits([&] {
    EXPECT_THAT(LIBC_NAMESPACE::setrlimit(RLIMIT_NOFILE, &orig_limits),
                Succeeds(0));
  });

  struct rlimit zero_limits = {0, orig_limits.rlim_max};
  ASSERT_THAT(LIBC_NAMESPACE::setrlimit(RLIMIT_NOFILE, &zero_limits),
              Succeeds(0));

  struct ifaddrs sentinel = {};
  struct ifaddrs *list = &sentinel;
  ASSERT_THAT(LIBC_NAMESPACE::getifaddrs(&list), Fails(EMFILE));
  ASSERT_EQ(list, &sentinel);
}

TEST_F(LlvmLibcGetIfAddrsLiveTest, FreeNullptr) {
  LIBC_NAMESPACE::freeifaddrs(nullptr);
}

#if defined(LIBC_ADD_NULL_CHECKS)
TEST_F(LlvmLibcGetIfAddrsLiveTest, NullPtrDeath) {
  ASSERT_DEATH([]() { LIBC_NAMESPACE::getifaddrs(nullptr); }, WITH_SIGNAL(-1));
}
#endif // defined(LIBC_ADD_NULL_CHECKS)
