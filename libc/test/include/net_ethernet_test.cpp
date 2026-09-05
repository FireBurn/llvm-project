//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the public net/ethernet.h header.
///
//===----------------------------------------------------------------------===//

#include "include/net/ethernet.h"
#include "test/UnitTest/Test.h"

TEST(LlvmLibcNetEthernetTest, MacrosHaveTheirValues) {
  static const struct {
    const char *name;
    long long actual;
    long long expected;
  } macros[] = {
      {"ETHER_ADDR_LEN", static_cast<long long>(ETHER_ADDR_LEN), 6LL},
      {"ETHER_TYPE_LEN", static_cast<long long>(ETHER_TYPE_LEN), 2LL},
      {"ETHER_CRC_LEN", static_cast<long long>(ETHER_CRC_LEN), 4LL},
      {"ETHER_HDR_LEN", static_cast<long long>(ETHER_HDR_LEN), 14LL},
      {"ETHER_MIN_LEN", static_cast<long long>(ETHER_MIN_LEN), 64LL},
      {"ETHER_MAX_LEN", static_cast<long long>(ETHER_MAX_LEN), 1518LL},
      {"ETHER_MAX_LEN_JUMBO", static_cast<long long>(ETHER_MAX_LEN_JUMBO),
       9018LL},
      {"ETHERTYPE_PUP", static_cast<long long>(ETHERTYPE_PUP), 512LL},
      {"ETHERTYPE_SPRITE", static_cast<long long>(ETHERTYPE_SPRITE), 1280LL},
      {"ETHERTYPE_IP", static_cast<long long>(ETHERTYPE_IP), 2048LL},
      {"ETHERTYPE_ARP", static_cast<long long>(ETHERTYPE_ARP), 2054LL},
      {"ETHERTYPE_REVARP", static_cast<long long>(ETHERTYPE_REVARP), 0x8035LL},
      {"ETHERTYPE_AT", static_cast<long long>(ETHERTYPE_AT), 0x809bLL},
      {"ETHERTYPE_AARP", static_cast<long long>(ETHERTYPE_AARP), 0x80f3LL},
      {"ETHERTYPE_VLAN", static_cast<long long>(ETHERTYPE_VLAN), 0x8100LL},
      {"ETHERTYPE_IPX", static_cast<long long>(ETHERTYPE_IPX), 0x8137LL},
      {"ETHERTYPE_IPV6", static_cast<long long>(ETHERTYPE_IPV6), 0x86ddLL},
      {"ETHERTYPE_LOOPBACK", static_cast<long long>(ETHERTYPE_LOOPBACK),
       0x9000LL},
      {"ETHERTYPE_TRAIL", static_cast<long long>(ETHERTYPE_TRAIL), 0x1000LL},
      {"ETHERTYPE_NTRAILER", static_cast<long long>(ETHERTYPE_NTRAILER), 16LL},
  };
  for (const auto &m : macros)
    EXPECT_EQ(m.actual, m.expected) << m.name;
}

TEST(LlvmLibcNetEthernetTest, MacrosAreDefined) {
#ifndef ETHER_IS_VALID_LEN
  FAIL() << "ETHER_IS_VALID_LEN is not defined";
#endif
}

TEST(LlvmLibcNetEthernetTest, TypesAreComplete) {
  EXPECT_GT(sizeof(struct ether_header), size_t(0));
#if defined(__x86_64__) && defined(__linux__)
  EXPECT_EQ(sizeof(struct ether_header), size_t(14));
#endif
}
