//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux specific declarations of macros from sys/sysmacros.h.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_LINUX_SYS_SYSMACROS_MACROS_H
#define LLVM_LIBC_MACROS_LINUX_SYS_SYSMACROS_MACROS_H

#ifdef __ANDROID__
// Android's libraries export no functions for these: bionic's header does the
// arithmetic itself.
#define major(dev)                                                             \
  ((unsigned)((((unsigned long long)(dev) >> 32) & 0xfffff000ULL) |            \
              (((unsigned long long)(dev) >> 8) & 0xfffULL)))
#define minor(dev)                                                             \
  ((unsigned)((((unsigned long long)(dev) >> 12) & 0xffffff00ULL) |            \
              ((unsigned long long)(dev) & 0xffULL)))
#define makedev(maj, min)                                                      \
  ((((unsigned long long)(maj) & 0xfffff000ULL) << 32) |                       \
   (((unsigned long long)(maj) & 0xfffULL) << 8) |                             \
   (((unsigned long long)(min) & 0xffffff00ULL) << 12) |                       \
   ((unsigned long long)(min) & 0xffULL))
#else
#define major(dev) gnu_dev_major(dev)
#define minor(dev) gnu_dev_minor(dev)
#define makedev(maj, min) gnu_dev_makedev(maj, min)
#endif // __ANDROID__

#endif // LLVM_LIBC_MACROS_LINUX_SYS_SYSMACROS_MACROS_H
