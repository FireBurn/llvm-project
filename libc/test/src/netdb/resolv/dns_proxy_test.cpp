//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests for the client of Android's name resolver.
///
//===----------------------------------------------------------------------===//

#include "hdr/netdb_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_addrinfo.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/CPP/stringstream.h"
#include "src/netdb/free_addresses.h"
#include "src/netdb/resolv/dns_proxy.h"
#include "src/sys/socket/shutdown.h"
#include "src/sys/socket/socketpair.h"
#include "src/unistd/close.h"
#include "src/unistd/read.h"
#include "src/unistd/write.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::cpp::string_view;
using LIBC_NAMESPACE::cpp::StringStream;

namespace {

// The answer of a resolver, put together from the pieces of its protocol.
struct Answer {
  char bytes[512];
  size_t size = 0;

  Answer &raw(const void *data, size_t length) {
    for (size_t i = 0; i < length; ++i)
      bytes[size++] = static_cast<const char *>(data)[i];
    return *this;
  }

  Answer &word(uint32_t value) {
    const unsigned char big_endian[4] = {
        static_cast<unsigned char>(value >> 24),
        static_cast<unsigned char>(value >> 16),
        static_cast<unsigned char>(value >> 8),
        static_cast<unsigned char>(value)};
    return raw(big_endian, sizeof(big_endian));
  }

  // A record for 192.0.2.<last> up to the length of the name.
  Answer &record(unsigned char last) {
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    const unsigned char ip[4] = {192, 0, 2, last};
    for (size_t i = 0; i < sizeof(ip); ++i)
      reinterpret_cast<unsigned char *>(&address.sin_addr)[i] = ip[i];
    return word(1)
        .word(0)
        .word(AF_INET)
        .word(SOCK_STREAM)
        .word(6)
        .word(sizeof(address))
        .raw(&address, sizeof(address));
  }
};

class LlvmLibcDnsProxyTest : public LIBC_NAMESPACE::testing::ErrnoCheckingTest {
public:
  // Gives the client an answer that is already waiting and then ends.
  int exchange(const Answer &answer, addrinfo **result) {
    int fds[2];
    if (LIBC_NAMESPACE::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0)
      return EAI_SYSTEM;
    const ssize_t written =
        LIBC_NAMESPACE::write(fds[1], answer.bytes, answer.size);
    EXPECT_EQ(written, static_cast<ssize_t>(answer.size));
    // The end of the answer, with the other direction left open.
    EXPECT_EQ(LIBC_NAMESPACE::shutdown(fds[1], SHUT_WR), 0);
    const int status = LIBC_NAMESPACE::resolv::exchange_with_proxy(
        fds[0], string_view("ask\0", 4), result);
    char sent[8];
    EXPECT_EQ(LIBC_NAMESPACE::read(fds[1], sent, sizeof(sent)), ssize_t(4));
    EXPECT_TRUE(string_view(sent, 4) == string_view("ask\0", 4));
    EXPECT_EQ(LIBC_NAMESPACE::close(fds[0]), 0);
    EXPECT_EQ(LIBC_NAMESPACE::close(fds[1]), 0);
    return status;
  }
};

} // anonymous namespace

TEST_F(LlvmLibcDnsProxyTest, CommandWithHints) {
  addrinfo hints = {};
  hints.ai_flags = AI_CANONNAME | AI_NUMERICSERV | AI_ADDRCONFIG;
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = 6;
  char buffer[128];
  StringStream command(buffer);
  ASSERT_TRUE(LIBC_NAMESPACE::resolv::write_proxy_command(
      command, "example.com", "80", &hints, 7));
  // The flags are numbered as in bionic: 2 + 8 + 1024.
  EXPECT_STREQ(command.str().data(), "getaddrinfo example.com 80 1034 2 1 6 7");
}

TEST_F(LlvmLibcDnsProxyTest, CommandWithoutHints) {
  char buffer[128];
  StringStream command(buffer);
  ASSERT_TRUE(LIBC_NAMESPACE::resolv::write_proxy_command(
      command, "example.com", nullptr, nullptr, 0));
  EXPECT_STREQ(command.str().data(), "getaddrinfo example.com ^ -1 -1 -1 -1 0");
}

TEST_F(LlvmLibcDnsProxyTest, CommandRefusesWhatTheResolverWouldSplit) {
  char buffer[128];
  StringStream space(buffer);
  EXPECT_FALSE(LIBC_NAMESPACE::resolv::write_proxy_command(
      space, "example.com 80", nullptr, nullptr, 0));
  StringStream quote(buffer);
  EXPECT_FALSE(LIBC_NAMESPACE::resolv::write_proxy_command(
      quote, "example.com", "\"80\"", nullptr, 0));
}

TEST_F(LlvmLibcDnsProxyTest, CommandTooLong) {
  char buffer[16];
  StringStream command(buffer);
  EXPECT_FALSE(LIBC_NAMESPACE::resolv::write_proxy_command(
      command, "example.com", nullptr, nullptr, 0));
}

TEST_F(LlvmLibcDnsProxyTest, TwoRecords) {
  Answer answer;
  answer.raw("222", 4);
  answer.record(1).word(12).raw("example.com", 12);
  answer.record(2).word(0);
  answer.word(0);

  addrinfo *result = nullptr;
  ASSERT_EQ(exchange(answer, &result), 0);
  ASSERT_TRUE(result != nullptr);
  EXPECT_EQ(result->ai_family, AF_INET);
  EXPECT_EQ(result->ai_socktype, SOCK_STREAM);
  EXPECT_EQ(result->ai_protocol, 6);
  EXPECT_STREQ(result->ai_canonname, "example.com");
  const auto *address = reinterpret_cast<const sockaddr_in *>(result->ai_addr);
  EXPECT_EQ(reinterpret_cast<const unsigned char *>(&address->sin_addr)[3],
            static_cast<unsigned char>(1));

  const addrinfo *second = result->ai_next;
  ASSERT_TRUE(second != nullptr);
  EXPECT_TRUE(second->ai_canonname == nullptr);
  address = reinterpret_cast<const sockaddr_in *>(second->ai_addr);
  EXPECT_EQ(reinterpret_cast<const unsigned char *>(&address->sin_addr)[3],
            static_cast<unsigned char>(2));
  EXPECT_TRUE(second->ai_next == nullptr);
  LIBC_NAMESPACE::internal::free_addresses(result);
}

TEST_F(LlvmLibcDnsProxyTest, NameNotFound) {
  Answer answer;
  answer.raw("401", 4);
  addrinfo *result = nullptr;
  EXPECT_EQ(exchange(answer, &result), EAI_NODATA);
  EXPECT_TRUE(result == nullptr);
}

TEST_F(LlvmLibcDnsProxyTest, NoAnswer) {
  addrinfo *result = nullptr;
  EXPECT_EQ(exchange(Answer(), &result), EAI_AGAIN);
  EXPECT_TRUE(result == nullptr);
}

TEST_F(LlvmLibcDnsProxyTest, AnswerEndsInTheSecondRecord) {
  Answer answer;
  answer.raw("222", 4);
  answer.record(1).word(0);
  answer.word(1).word(0);
  addrinfo *result = nullptr;
  EXPECT_EQ(exchange(answer, &result), EAI_FAIL);
  EXPECT_TRUE(result == nullptr);
}

TEST_F(LlvmLibcDnsProxyTest, AddressOfTheWrongSize) {
  Answer answer;
  answer.raw("222", 4);
  answer.word(1).word(0).word(AF_INET).word(SOCK_STREAM).word(6).word(200);
  addrinfo *result = nullptr;
  EXPECT_EQ(exchange(answer, &result), EAI_FAIL);
  EXPECT_TRUE(result == nullptr);
}

TEST_F(LlvmLibcDnsProxyTest, NameWithoutAnEnd) {
  Answer answer;
  answer.raw("222", 4);
  answer.record(1).word(4).raw("name", 4);
  answer.word(0);
  addrinfo *result = nullptr;
  EXPECT_EQ(exchange(answer, &result), EAI_FAIL);
  EXPECT_TRUE(result == nullptr);
}
