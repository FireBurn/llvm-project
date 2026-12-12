//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Reaching the posix_spawn objects.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_SPAWN_SPAWN_OBJECT_H
#define LLVM_LIBC_SRC_SPAWN_SPAWN_OBJECT_H

#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

// The record behind a posix_spawnattr_t or posix_spawn_file_actions_t, which
// on Android is a pointer to it and elsewhere is the record itself.
template <typename T> LIBC_INLINE auto spawn_object(T *object) {
#ifdef LIBC_TARGET_OS_IS_ANDROID
  return *object;
#else
  return object;
#endif
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_SPAWN_SPAWN_OBJECT_H
