//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of posix_spawn_file_actions_addchdir_np
///
//===----------------------------------------------------------------------===//

#include "posix_spawn_file_actions_addchdir_np.h"

#include "file_actions.h"
#include "hdr/errno_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/null_check.h"

#include <spawn.h>

namespace LIBC_NAMESPACE_DECL {

// Says where the child is to start, so that a caller wanting it in a
// directory of its own still has one call which does the whole thing.
LLVM_LIBC_FUNCTION(int, posix_spawn_file_actions_addchdir_np,
                   (posix_spawn_file_actions_t *__restrict actions,
                    const char *__restrict path)) {
  if (actions == nullptr)
    return EINVAL;
  LIBC_CRASH_ON_NULLPTR(path);

  auto act = SpawnFileChdirAction::create(path);
  if (!act)
    return ENOMEM;
  BaseSpawnFileAction::add_action(actions, act.take_unique());

  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
