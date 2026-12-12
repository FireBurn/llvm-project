//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Macros defined in net/if.h header file.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_LINUX_NET_IF_MACROS_H
#define LLVM_LIBC_MACROS_LINUX_NET_IF_MACROS_H

#include "uapi-compat-macros.h"

#define IF_NAMESIZE 16
#if !(defined(__UAPI_DEF_IF_IFNAMSIZ) && __UAPI_DEF_IF_IFNAMSIZ &&             \
      defined(_LINUX_IF_H))
#ifdef __ANDROID__
// Written as the kernel writes it, which Android sources repeat.
#define IFNAMSIZ 16
#else
#define IFNAMSIZ IF_NAMESIZE
#endif
#undef __UAPI_DEF_IF_IFNAMSIZ
#define __UAPI_DEF_IF_IFNAMSIZ 0
#endif

// Interface flags, as the SIOCGIFFLAGS ioctl reports them.
#if !(defined(__UAPI_DEF_IF_NET_DEVICE_FLAGS) &&                               \
      __UAPI_DEF_IF_NET_DEVICE_FLAGS && defined(_LINUX_IF_H))
#define IFF_UP 0x1
#define IFF_BROADCAST 0x2
#define IFF_DEBUG 0x4
#define IFF_LOOPBACK 0x8
#define IFF_POINTOPOINT 0x10
#define IFF_NOTRAILERS 0x20
#define IFF_RUNNING 0x40
#define IFF_NOARP 0x80
#define IFF_PROMISC 0x100
#define IFF_ALLMULTI 0x200
#define IFF_MASTER 0x400
#define IFF_SLAVE 0x800
#define IFF_MULTICAST 0x1000
#define IFF_PORTSEL 0x2000
#define IFF_AUTOMEDIA 0x4000
#define IFF_DYNAMIC 0x8000

#undef __UAPI_DEF_IF_NET_DEVICE_FLAGS
#define __UAPI_DEF_IF_NET_DEVICE_FLAGS 0
#endif

#endif // LLVM_LIBC_MACROS_LINUX_NET_IF_MACROS_H
