//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests for the exchange with one name server.
///
//===----------------------------------------------------------------------===//

#include "hdr/sys_socket_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/socklen_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_sockaddr_in.h"
#include "src/netdb/resolv/ask_server.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/sys/socket/bind.h"
#include "src/sys/socket/getsockname.h"
#include "src/sys/socket/recvfrom.h"
#include "src/sys/socket/sendto.h"
#include "src/sys/socket/socket.h"
#include "src/unistd/close.h"
#include "test/IntegrationTest/test.h"

#include <pthread.h>

static int server_fd;

static int local_socket(struct sockaddr_in &address) {
  int fd = LIBC_NAMESPACE::socket(AF_INET, SOCK_DGRAM, 0);
  address = {};
  address.sin_family = AF_INET;
  auto *bytes = reinterpret_cast<unsigned char *>(&address.sin_addr);
  bytes[0] = 127;
  bytes[3] = 1;
  auto *generic = reinterpret_cast<struct sockaddr *>(&address);
  if (LIBC_NAMESPACE::bind(fd, generic, sizeof(address)) != 0)
    return -1;
  socklen_t size = sizeof(address);
  if (LIBC_NAMESPACE::getsockname(fd, generic, &size) != 0)
    return -1;
  return fd;
}

static void *serve(void *) {
  unsigned char question[16];
  struct sockaddr_in client = {};
  socklen_t size = sizeof(client);
  auto *to = reinterpret_cast<struct sockaddr *>(&client);
  const ssize_t length = LIBC_NAMESPACE::recvfrom(
      server_fd, question, sizeof(question), 0, to, &size);
  if (length != 3)
    return nullptr;

  // Another address answers first with the right identifier.
  struct sockaddr_in elsewhere;
  const int impostor = local_socket(elsewhere);
  const unsigned char forged[] = {question[0], question[1], 'x'};
  LIBC_NAMESPACE::sendto(impostor, forged, sizeof(forged), 0, to, size);
  LIBC_NAMESPACE::close(impostor);

  // Then the server answers a question asked earlier, and at last this one.
  const unsigned char late[] = {
      question[0], static_cast<unsigned char>(question[1] + 1), 'y'};
  LIBC_NAMESPACE::sendto(server_fd, late, sizeof(late), 0, to, size);
  const unsigned char right[] = {question[0], question[1], 'z'};
  LIBC_NAMESPACE::sendto(server_fd, right, sizeof(right), 0, to, size);
  return nullptr;
}

TEST_MAIN() {
  struct sockaddr_in address;
  server_fd = local_socket(address);
  ASSERT_TRUE(server_fd >= 0);

  LIBC_NAMESPACE::resolv::Nameserver server = {};
  server.family = AF_INET;
  server.bytes[0] = 127;
  server.bytes[3] = 1;
  server.port = address.sin_port;

  pthread_t thread;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(&thread, nullptr, serve, nullptr),
            0);
  const unsigned char question[] = {1, 2, 'q'};
  unsigned char answer[16];
  ASSERT_EQ(LIBC_NAMESPACE::resolv::ask_server(
                server, 10, question, sizeof(question), answer, sizeof(answer)),
            size_t(3));
  ASSERT_EQ(answer[2], static_cast<unsigned char>('z'));
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, nullptr), 0);

  // Nobody answers this one.
  ASSERT_EQ(LIBC_NAMESPACE::resolv::ask_server(
                server, 1, question, sizeof(question), answer, sizeof(answer)),
            size_t(0));
  ASSERT_EQ(LIBC_NAMESPACE::close(server_fd), 0);
  return 0;
}
