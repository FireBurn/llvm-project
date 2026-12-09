//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Macros defined in netdb.h header file for Linux.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_LINUX_NETDB_MACROS_H
#define LLVM_LIBC_MACROS_LINUX_NETDB_MACROS_H

#define AI_PASSIVE 0x0001
#define AI_CANONNAME 0x0002
#define AI_NUMERICHOST 0x0004
#ifdef __ANDROID__ // bionic's values
#define AI_V4MAPPED 2048
#define AI_ALL 256
#define AI_ADDRCONFIG 1024
#define AI_NUMERICSERV 8
#else
#define AI_V4MAPPED 0x0008
#define AI_ALL 0x0010
#define AI_ADDRCONFIG 0x0020
#define AI_NUMERICSERV 0x0400
#endif

// The AI_ flags getaddrinfo accepts in its hints.
#define AI_MASK                                                                \
  (AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST | AI_NUMERICSERV | AI_ADDRCONFIG)

#ifdef __ANDROID__
// bionic keeps the BSD values, which are positive.
#define EAI_BADFLAGS 3
#define EAI_NONAME 8
#define EAI_AGAIN 2
#define EAI_FAIL 4
#define EAI_FAMILY 5
#define EAI_SOCKTYPE 10
#define EAI_SERVICE 9
#define EAI_MEMORY 6
#define EAI_SYSTEM 11
#define EAI_OVERFLOW 14
#define EAI_BADHINTS 12
#define EAI_PROTOCOL 13
#define EAI_NODATA 7
#define EAI_ADDRFAMILY 1
#define EAI_MAX 15
#else
#define EAI_BADFLAGS -1
#define EAI_NONAME -2
#define EAI_AGAIN -3
#define EAI_FAIL -4
#define EAI_FAMILY -6
#define EAI_SOCKTYPE -7
#define EAI_SERVICE -8
#define EAI_MEMORY -10
#define EAI_SYSTEM -11
#define EAI_OVERFLOW -12

// Two more, which the resolver Android uses reports.
#define EAI_BADHINTS -13
#define EAI_PROTOCOL -14

// Two the GNU library added, which code written against it uses.
#define EAI_NODATA -5
#define EAI_ADDRFAMILY -9

// One past the last of the EAI_ values, for code that sizes a table by them.
#define EAI_MAX 15
#endif // __ANDROID__

// Flags for getnameinfo.
#ifdef __ANDROID__
#define NI_NOFQDN 0x00000001
#define NI_NUMERICHOST 0x00000002
#define NI_NAMEREQD 0x00000004
#define NI_NUMERICSERV 0x00000008
#define NI_DGRAM 0x00000010
#else
#define NI_NUMERICHOST 1
#define NI_NUMERICSERV 2
#define NI_NOFQDN 4
#define NI_NAMEREQD 8
#define NI_DGRAM 16
#endif // __ANDROID__
#define NI_NUMERICSCOPE 256

// How much room getnameinfo may need for what it writes.
#define NI_MAXHOST 1025
#define NI_MAXSERV 32

// The values gethostbyname reports failures with, through h_errno.
#define HOST_NOT_FOUND 1
#define TRY_AGAIN 2
#define NO_RECOVERY 3
#define NO_DATA 4
#define NO_ADDRESS NO_DATA

// What h_errno holds when the failure is in errno instead, and when none is.
#define NETDB_INTERNAL -1
#define NETDB_SUCCESS 0

// What separates an address from the scope it is in, as in fe80::1%eth0.
#define SCOPE_DELIMITER '%'

// Where the hosts file is.
#ifdef __ANDROID__
#define _PATH_HOSTS "/system/etc/hosts"
#else
#define _PATH_HOSTS "/etc/hosts"
#endif

#endif // LLVM_LIBC_MACROS_LINUX_NETDB_MACROS_H
