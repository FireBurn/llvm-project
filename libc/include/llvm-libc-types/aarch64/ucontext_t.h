//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of type ucontext_t
///
//===----------------------------------------------------------------------===//

// Note: Definitions in this file are based on the Linux kernel ABI.

#ifndef LLVM_LIBC_TYPES_AARCH64_UCONTEXT_T_H
#define LLVM_LIBC_TYPES_AARCH64_UCONTEXT_T_H

#include "../sigset_t.h"
#ifdef __ANDROID__
#include "../sigset64_t.h"
#endif
#include "../stack_t.h"
#include "mcontext_t.h"

#ifdef __ANDROID__
// C++ names carry the tag, so it has to be the one in Android's binaries.
typedef struct ucontext {
#else
typedef struct ucontext_t {
#endif
  // The kernel's struct ucontext. Its signal mask is padded to 1024 bits,
  // which is the size of sigset_t here, and the machine context is 16 byte
  // aligned.
  unsigned long uc_flags;
#ifdef __ANDROID__
  struct ucontext *uc_link;
#else
  struct ucontext_t *uc_link;
#endif
  stack_t uc_stack;
#ifdef __ANDROID__
  // bionic names the same mask a second way.
  union {
    sigset_t uc_sigmask;
    sigset64_t uc_sigmask64;
  };
  // The kernel leaves room for 1024 signals, and bionic's sigset_t does not
  // fill it.
  char __padding[128 - sizeof(sigset_t)];
#else
  sigset_t uc_sigmask;
#endif
  // Said here too, as not every copy of the kernel's record asks for it.
  mcontext_t uc_mcontext __attribute__((__aligned__(16)));
} ucontext_t;

#if defined(__cplusplus)
static_assert(__builtin_offsetof(ucontext_t, uc_mcontext) == 176,
              "uc_mcontext must be where the kernel puts it");
#endif

#endif // LLVM_LIBC_TYPES_AARCH64_UCONTEXT_T_H
