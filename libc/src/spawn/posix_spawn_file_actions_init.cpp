//===-- Implementation of posix_spawn_file_actions_init -------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "posix_spawn_file_actions_init.h"

#include "hdr/errno_macros.h"
#include "src/__support/CPP/new.h"
#include "src/__support/alloc-checker.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"
#include "src/spawn/spawn_object.h"

#include <spawn.h>

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, posix_spawn_file_actions_init,
                   (posix_spawn_file_actions_t * actions)) {
#ifdef LIBC_TARGET_OS_IS_ANDROID
  if (actions == nullptr)
    return EINVAL;
  AllocChecker ac;
  auto *object = new (ac) __posix_spawn_file_actions{};
  if (!ac)
    return ENOMEM;
  *actions = object;
  return 0;
#else
  internal::spawn_object(actions)->__front = nullptr;
  internal::spawn_object(actions)->__back = nullptr;
  return 0;
#endif
}

} // namespace LIBC_NAMESPACE_DECL
