//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
///
/// \file
/// Unittests for the netdb functions that use the caller's buffer.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/netdb_macros.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/types/struct_hostent.h"
#include "hdr/types/struct_netent.h"
#include "hdr/types/struct_protoent.h"
#include "hdr/types/struct_servent.h"
#include "src/netdb/endnetent.h"
#include "src/netdb/endprotoent.h"
#include "src/netdb/endservent.h"
#include "src/netdb/gethostbyaddr_r.h"
#include "src/netdb/gethostbyname2_r.h"
#include "src/netdb/getnetbyaddr_r.h"
#include "src/netdb/getnetbyname_r.h"
#include "src/netdb/getnetent_r.h"
#include "src/netdb/getprotobyname_r.h"
#include "src/netdb/getprotobynumber_r.h"
#include "src/netdb/getprotoent_r.h"
#include "src/netdb/getservbyname.h"
#include "src/netdb/getservent_r.h"
#include "src/netdb/setnetent.h"
#include "src/netdb/setprotoent.h"
#include "src/netdb/setservent.h"
#include "test/UnitTest/Test.h"

// The networks, protocols and services are the system's, which may have none,
// so for those the tests check that the functions agree with each other.

static constexpr size_t LARGE = 4096;
static constexpr size_t SMALL = 1;

TEST(LlvmLibcNetdbReentrantTest, HostByNameOfAFamily) {
  struct hostent host;
  struct hostent *result = nullptr;
  char buffer[LARGE];
  int error = 0;
  ASSERT_EQ(LIBC_NAMESPACE::gethostbyname2_r("::1", AF_INET6, &host, buffer,
                                             sizeof(buffer), &result, &error),
            0);
  ASSERT_TRUE(result == &host);
  EXPECT_EQ(host.h_addrtype, AF_INET6);
  EXPECT_EQ(host.h_length, 16);
  EXPECT_EQ(host.h_addr_list[0][15], char(1));

  EXPECT_EQ(LIBC_NAMESPACE::gethostbyname2_r("::1", AF_INET6, &host, buffer,
                                             SMALL, &result, &error),
            ERANGE);
  EXPECT_TRUE(result == nullptr);
  EXPECT_EQ(error, NETDB_INTERNAL);
  EXPECT_EQ(LIBC_NAMESPACE::gethostbyname2_r("::1", AF_INET6, nullptr, buffer,
                                             sizeof(buffer), &result, &error),
            EINVAL);
}

TEST(LlvmLibcNetdbReentrantTest, HostByAddressOfAnUnknownFamily) {
  struct hostent host;
  struct hostent *result = &host;
  char buffer[LARGE];
  int error = 0;
  const char address[4] = {127, 0, 0, 1};
  EXPECT_EQ(LIBC_NAMESPACE::gethostbyaddr_r(address, sizeof(address), -1, &host,
                                            buffer, sizeof(buffer), &result,
                                            &error),
            0);
  EXPECT_TRUE(result == nullptr);
  EXPECT_NE(error, 0);
}

TEST(LlvmLibcNetdbReentrantTest, Networks) {
  struct netent first, other;
  struct netent *result = &first;
  char first_buffer[LARGE], buffer[LARGE];
  int error = 0;
  EXPECT_EQ(LIBC_NAMESPACE::getnetbyname_r("no such network", &other, buffer,
                                           sizeof(buffer), &result, &error),
            0);
  EXPECT_TRUE(result == nullptr);
  EXPECT_EQ(error, HOST_NOT_FOUND);

  LIBC_NAMESPACE::setnetent(0);
  const int status = LIBC_NAMESPACE::getnetent_r(
      &first, first_buffer, sizeof(first_buffer), &result, &error);
  LIBC_NAMESPACE::endnetent();
  if (status != 0)
    return;
  ASSERT_TRUE(result == &first);
  ASSERT_EQ(LIBC_NAMESPACE::getnetbyaddr_r(first.n_net, AF_INET, &other, buffer,
                                           sizeof(buffer), &result, &error),
            0);
  ASSERT_TRUE(result == &other);
  EXPECT_EQ(other.n_net, first.n_net);
  EXPECT_EQ(LIBC_NAMESPACE::getnetbyaddr_r(first.n_net, AF_INET, &other, buffer,
                                           SMALL, &result, &error),
            ERANGE);
  EXPECT_TRUE(result == nullptr);
}

TEST(LlvmLibcNetdbReentrantTest, Protocols) {
  struct protoent first, other;
  struct protoent *result = &first;
  char first_buffer[LARGE], buffer[LARGE];
  EXPECT_EQ(LIBC_NAMESPACE::getprotobynumber_r(-1, &other, buffer,
                                               sizeof(buffer), &result),
            0);
  EXPECT_TRUE(result == nullptr);

  LIBC_NAMESPACE::setprotoent(0);
  // An entry that does not fit is the next one again.
  const int small =
      LIBC_NAMESPACE::getprotoent_r(&first, first_buffer, SMALL, &result);
  const int status = LIBC_NAMESPACE::getprotoent_r(
      &first, first_buffer, sizeof(first_buffer), &result);
  LIBC_NAMESPACE::endprotoent();
  if (status != 0)
    return;
  EXPECT_EQ(small, ERANGE);
  ASSERT_TRUE(result == &first);
  ASSERT_EQ(LIBC_NAMESPACE::getprotobynumber_r(first.p_proto, &other, buffer,
                                               sizeof(buffer), &result),
            0);
  ASSERT_TRUE(result == &other);
  EXPECT_EQ(other.p_proto, first.p_proto);
  ASSERT_EQ(LIBC_NAMESPACE::getprotobyname_r(first.p_name, &other, buffer,
                                             sizeof(buffer), &result),
            0);
  ASSERT_TRUE(result == &other);
  EXPECT_STREQ(other.p_name, first.p_name);
}

TEST(LlvmLibcNetdbReentrantTest, Services) {
  struct servent first;
  struct servent *result = &first;
  char buffer[LARGE];
  LIBC_NAMESPACE::setservent(0);
  const int small =
      LIBC_NAMESPACE::getservent_r(&first, buffer, SMALL, &result);
  EXPECT_TRUE(result == nullptr);
  const int status =
      LIBC_NAMESPACE::getservent_r(&first, buffer, sizeof(buffer), &result);
  LIBC_NAMESPACE::endservent();
  if (status != 0)
    return;
  EXPECT_EQ(small, ERANGE);
  ASSERT_TRUE(result == &first);
  EXPECT_TRUE(first.s_name >= buffer && first.s_name < buffer + sizeof(buffer));
}

// A lookup between the two calls does not lose the entry that did not fit.
TEST(LlvmLibcNetdbReentrantTest, LookupDuringARetry) {
  struct servent entry;
  struct servent *result = nullptr;
  char buffer[LARGE];
  char expected[LARGE];
  LIBC_NAMESPACE::setservent(0);
  const int status =
      LIBC_NAMESPACE::getservent_r(&entry, expected, sizeof(expected), &result);
  LIBC_NAMESPACE::endservent();
  if (status != 0)
    return;
  const char *first = entry.s_name;

  LIBC_NAMESPACE::setservent(0);
  EXPECT_EQ(LIBC_NAMESPACE::getservent_r(&entry, buffer, SMALL, &result),
            ERANGE);
  LIBC_NAMESPACE::getservbyname("no such service", nullptr);
  ASSERT_EQ(
      LIBC_NAMESPACE::getservent_r(&entry, buffer, sizeof(buffer), &result), 0);
  EXPECT_STREQ(entry.s_name, first);
  LIBC_NAMESPACE::endservent();
}
