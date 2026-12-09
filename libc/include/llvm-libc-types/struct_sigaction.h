//===-- Definition of struct __sigaction ----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_STRUCT_SIGACTION_H
#define LLVM_LIBC_TYPES_STRUCT_SIGACTION_H

#include "siginfo_t.h"
#include "sigset_t.h"

struct sigaction {
#if defined(__ANDROID__) && defined(__LP64__)
  // bionic puts the flags first.
  int sa_flags;
#endif
  union {
    void (*sa_handler)(int);
    void (*sa_sigaction)(int, siginfo_t *, void *);
  };
  sigset_t sa_mask;
#if !(defined(__ANDROID__) && defined(__LP64__))
  int sa_flags;
#endif
#ifdef __linux__
  // This field is present on linux for most targets.
  void (*sa_restorer)(void);
#endif
};

#endif // LLVM_LIBC_TYPES_STRUCT_SIGACTION_H
