//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of macros from sys/signalfd.h
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_HDR_SYS_SIGNALFD_MACROS_H
#define LLVM_LIBC_HDR_SYS_SIGNALFD_MACROS_H

#ifdef LIBC_FULL_BUILD

#include "include/llvm-libc-macros/sys-signalfd-macros.h"

#else // Overlay mode

#include <sys/signalfd.h>

#endif // LIBC_FULL_BUILD

#endif // LLVM_LIBC_HDR_SYS_SIGNALFD_MACROS_H
