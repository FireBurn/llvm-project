//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests for the resolver functions against a server on the loopback
///
//===----------------------------------------------------------------------===//

#include "hdr/netdb_macros.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/socklen_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct___res_state.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "src/netdb/__h_errno_location.h"
#include "src/netdb/resolv/dns_message.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/resolv/res_init.h"
#include "src/resolv/res_mkquery.h"
#include "src/resolv/res_query.h"
#include "src/resolv/res_search.h"
#include "src/resolv/res_send.h"
#include "src/resolv/res_state.h"
#include "src/sys/socket/bind.h"
#include "src/sys/socket/getsockname.h"
#include "src/sys/socket/recvfrom.h"
#include "src/sys/socket/sendto.h"
#include "src/sys/socket/socket.h"
#include "src/unistd/close.h"
#include "test/IntegrationTest/test.h"

#include <pthread.h>

using LIBC_NAMESPACE::resolv::CLASS_IN;
using LIBC_NAMESPACE::resolv::TYPE_A;

static constexpr size_t HEADER_SIZE = 12;

static int server_fd;

// Answers questions until one is about a name starting with "q". The first
// letter of the name decides the answer.
static void *serve(void *) {
  while (true) {
    unsigned char message[512];
    struct sockaddr_in client = {};
    socklen_t size = sizeof(client);
    auto *to = reinterpret_cast<struct sockaddr *>(&client);
    const ssize_t length = LIBC_NAMESPACE::recvfrom(
        server_fd, message, sizeof(message), 0, to, &size);
    if (length <= static_cast<ssize_t>(HEADER_SIZE + 1))
      return nullptr;

    const unsigned char label_size = message[HEADER_SIZE];
    const unsigned char first = message[HEADER_SIZE + 1];
    message[2] |= 0x80; // This is a response.
    message[3] = 0;
    if (first == 'm') // missing
      message[3] = 3;
    else if (first == 'b') // broken
      message[3] = 2;
    else if (first == 'r') // refused
      message[3] = 5;
    else if (first == 's' && message[HEADER_SIZE + 1 + label_size] == 0)
      message[3] = 3;      // short, which exists only in the search domain
    else if (first != 'e') // anything but empty
      message[7] = 1;
    LIBC_NAMESPACE::sendto(server_fd, message, static_cast<size_t>(length), 0,
                           to, size);
    if (first == 'q') // quit
      return nullptr;
  }
}

static int ask(const char *name) {
  unsigned char answer[512];
  return LIBC_NAMESPACE::res_query(name, CLASS_IN, TYPE_A, answer,
                                   sizeof(answer));
}

TEST_MAIN() {
  struct sockaddr_in address = {};
  address.sin_family = AF_INET;
  auto *bytes = reinterpret_cast<unsigned char *>(&address.sin_addr);
  bytes[0] = 127;
  bytes[3] = 1;
  auto *generic = reinterpret_cast<struct sockaddr *>(&address);
  server_fd = LIBC_NAMESPACE::socket(AF_INET, SOCK_DGRAM, 0);
  ASSERT_TRUE(server_fd >= 0);
  ASSERT_EQ(LIBC_NAMESPACE::bind(server_fd, generic, sizeof(address)), 0);
  socklen_t size = sizeof(address);
  ASSERT_EQ(LIBC_NAMESPACE::getsockname(server_fd, generic, &size), 0);

  // A program may name its own servers and search domains in the state.
  LIBC_NAMESPACE::res_init();
  struct __res_state *state = LIBC_NAMESPACE::__res_state();
  state->options |= RES_INIT | RES_DNSRCH;
  state->nscount = 1;
  state->nsaddr_list[0] = address;
  state->ndots = 1;
  char domain[] = "example.com";
  state->dnsrch[0] = domain;
  state->dnsrch[1] = nullptr;

  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, serve, nullptr),
            0);

  int *error = LIBC_NAMESPACE::__h_errno_location();
  ASSERT_TRUE(ask("good.example.com") > static_cast<int>(HEADER_SIZE));
  ASSERT_EQ(ask("missing.example.com"), -1);
  ASSERT_EQ(*error, HOST_NOT_FOUND);
  ASSERT_EQ(ask("broken.example.com"), -1);
  ASSERT_EQ(*error, TRY_AGAIN);
  ASSERT_EQ(ask("refused.example.com"), -1);
  ASSERT_EQ(*error, NO_RECOVERY);
  ASSERT_EQ(ask("empty.example.com"), -1);
  ASSERT_EQ(*error, NO_DATA);

  // A name without a dot is looked for in the search domain.
  unsigned char answer[512];
  ASSERT_EQ(ask("short"), -1);
  ASSERT_TRUE(LIBC_NAMESPACE::res_search("short", CLASS_IN, TYPE_A, answer,
                                         sizeof(answer)) > 0);
  // One that ends in a dot is not.
  ASSERT_EQ(LIBC_NAMESPACE::res_search("short.", CLASS_IN, TYPE_A, answer,
                                       sizeof(answer)),
            -1);
  ASSERT_EQ(*error, HOST_NOT_FOUND);

  unsigned char query[512];
  const int length = LIBC_NAMESPACE::res_mkquery(
      LIBC_NAMESPACE::resolv::OPCODE_QUERY, "quit.example.com", CLASS_IN,
      TYPE_A, nullptr, 0, nullptr, query, sizeof(query));
  ASSERT_TRUE(length > 0);
  ASSERT_EQ(LIBC_NAMESPACE::res_send(query, length, answer, sizeof(answer)),
            length);

  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, nullptr), 0);
  ASSERT_EQ(LIBC_NAMESPACE::close(server_fd), 0);
  return 0;
}
