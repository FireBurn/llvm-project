//===-- Accessors for pthread attribute objects -----------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Accessors for pthread_barrierattr_t and pthread_rwlockattr_t, which on
/// Android are bare integers, as bionic's are, and elsewhere structs.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_THREADS_PTHREAD_ATTR_BITS_H
#define LLVM_LIBC_SRC___SUPPORT_THREADS_PTHREAD_ATTR_BITS_H

#include "hdr/types/pthread_barrierattr_t.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include <pthread.h> // pthread_rwlockattr_t

namespace LIBC_NAMESPACE_DECL {

namespace barrierattr {
#ifdef __ANDROID__
LIBC_INLINE int pshared(const pthread_barrierattr_t &a) { return a; }
LIBC_INLINE void set_pshared(pthread_barrierattr_t &a, int value) { a = value; }
#else
LIBC_INLINE int pshared(const pthread_barrierattr_t &a) { return a.pshared; }
LIBC_INLINE void set_pshared(pthread_barrierattr_t &a, int value) {
  a.pshared = value;
}
#endif
} // namespace barrierattr

namespace rwlockattr {
#ifdef __ANDROID__
// The process shared setting in the low half, the preference in the high one.
LIBC_INLINE int pshared(const pthread_rwlockattr_t &a) {
  return static_cast<int>(static_cast<unsigned long>(a));
}
LIBC_INLINE int pref(const pthread_rwlockattr_t &a) {
  return static_cast<int>(static_cast<unsigned long>(a) >> 32);
}
LIBC_INLINE void set(pthread_rwlockattr_t &a, int shared, int preference) {
  a = static_cast<pthread_rwlockattr_t>(
      (static_cast<unsigned long>(static_cast<unsigned int>(preference))
       << 32) |
      static_cast<unsigned int>(shared));
}
#else
LIBC_INLINE int pshared(const pthread_rwlockattr_t &a) { return a.pshared; }
LIBC_INLINE int pref(const pthread_rwlockattr_t &a) { return a.pref; }
LIBC_INLINE void set(pthread_rwlockattr_t &a, int shared, int preference) {
  a.pshared = shared;
  a.pref = preference;
}
#endif
LIBC_INLINE void set_pshared(pthread_rwlockattr_t &a, int value) {
  set(a, value, pref(a));
}
LIBC_INLINE void set_pref(pthread_rwlockattr_t &a, int value) {
  set(a, pshared(a), value);
}
} // namespace rwlockattr

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_THREADS_PTHREAD_ATTR_BITS_H
