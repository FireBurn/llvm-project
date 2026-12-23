//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Support for the static mutex initialisers in Android binaries.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_PTHREAD_ANDROID_MUTEX_INITIALIZER_H
#define LLVM_LIBC_SRC_PTHREAD_ANDROID_MUTEX_INITIALIZER_H

#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/optimization.h" // LIBC_LIKELY

#include <pthread.h>

namespace LIBC_NAMESPACE_DECL {

// The static initialisers in Android binaries store the type of the mutex in
// bits 14 and 15 of the first word, where the futex word is here. Move it to
// the kind before the mutex is first used.
LIBC_INLINE void
adopt_android_initializer([[maybe_unused]] pthread_mutex_t *mutex) {
#ifdef __ANDROID__
  constexpr unsigned TYPE_SHIFT = 14;
  constexpr unsigned RECURSIVE = 1U << TYPE_SHIFT;
  constexpr unsigned ERRORCHECK = 2U << TYPE_SHIFT;
  constexpr int KIND_TYPE_MASK = 3;

  auto *word = reinterpret_cast<unsigned *>(mutex);
  unsigned value = __atomic_load_n(word, __ATOMIC_RELAXED);
  if (LIBC_LIKELY(value != RECURSIVE && value != ERRORCHECK))
    return;
  // The futex word of a robust or priority inheriting mutex is the thread ID of
  // its owner, which can have the same value.
  if ((__atomic_load_n(&mutex->__kind, __ATOMIC_RELAXED) & ~KIND_TYPE_MASK) !=
      0)
    return;
  // Every thread that gets here stores the same kind, and only one of them
  // clears the word.
  __atomic_store_n(&mutex->__kind, static_cast<int>(value >> TYPE_SHIFT),
                   __ATOMIC_RELAXED);
  __atomic_compare_exchange_n(word, &value, 0U, /*weak=*/false,
                              __ATOMIC_RELEASE, __ATOMIC_RELAXED);
#endif
}

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_PTHREAD_ANDROID_MUTEX_INITIALIZER_H
