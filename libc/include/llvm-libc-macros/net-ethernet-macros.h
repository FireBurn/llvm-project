//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Macros defined in net/ethernet.h header file
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_NET_ETHERNET_MACROS_H
#define LLVM_LIBC_MACROS_NET_ETHERNET_MACROS_H

// The shape of an Ethernet frame.
#define ETH_ALEN 6         // Octets in one address.
#define ETH_TLEN 2         // Octets in the type field.
#define ETH_HLEN 14        // Octets in the header.
#define ETH_ZLEN 60        // Least octets in a frame, the checksum aside.
#define ETH_DATA_LEN 1500  // Most octets a frame may carry.
#define ETH_FRAME_LEN 1514 // Most octets in a frame, the checksum aside.
#define ETH_FCS_LEN 4      // Octets in the checksum.
#define ETH_MIN_MTU 68
#define ETH_MAX_MTU 0xFFFFU

// The BSD spellings of the same, which is what the structures here use.
#define ETHER_ADDR_LEN ETH_ALEN
#define ETHER_TYPE_LEN ETH_TLEN
#define ETHER_CRC_LEN ETH_FCS_LEN
#define ETHER_HDR_LEN ETH_HLEN
#define ETHER_MIN_LEN (ETH_ZLEN + ETHER_CRC_LEN)
#define ETHER_MAX_LEN (ETH_FRAME_LEN + ETHER_CRC_LEN)
#define ETHER_MAX_LEN_JUMBO 9018
#define ETHER_IS_VALID_LEN(len)                                                \
  ((len) >= ETHER_MIN_LEN && (len) <= ETHER_MAX_LEN)

// What the type field says the frame carries, in the older spelling.
#define ETHERTYPE_PUP 0x0200
#define ETHERTYPE_SPRITE 0x0500
#define ETHERTYPE_IP 0x0800
#define ETHERTYPE_ARP 0x0806
#define ETHERTYPE_REVARP 0x8035
#define ETHERTYPE_AT 0x809B
#define ETHERTYPE_AARP 0x80F3
#define ETHERTYPE_VLAN 0x8100
#define ETHERTYPE_IPX 0x8137
#define ETHERTYPE_IPV6 0x86dd
#define ETHERTYPE_LOOPBACK 0x9000

// A type field below this is a length instead, and the frame carries a
// trailer.
#define ETHERTYPE_TRAIL 0x1000
#define ETHERTYPE_NTRAILER 16

#endif // LLVM_LIBC_MACROS_NET_ETHERNET_MACROS_H
