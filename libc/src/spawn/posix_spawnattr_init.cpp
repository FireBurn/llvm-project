//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of posix_spawnattr_init
///
//===----------------------------------------------------------------------===//

#include "src/spawn/posix_spawnattr_init.h"

#include "hdr/errno_macros.h"
#include "hdr/spawn_macros.h"
#include "hdr/types/posix_spawnattr_t.h"
#include "src/__support/CPP/new.h"
#include "src/__support/alloc-checker.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"

namespace LIBC_NAMESPACE_DECL {

// These report the error rather than setting errno, which is what every
// call in this family does.
LLVM_LIBC_FUNCTION(int, posix_spawnattr_init, (posix_spawnattr_t * attr)) {
#ifdef LIBC_TARGET_OS_IS_ANDROID
  if (attr == nullptr)
    return EINVAL;
  AllocChecker ac;
  auto *object = new (ac) __posix_spawnattr{};
  if (!ac)
    return ENOMEM;
  *attr = object;
  return 0;
#else
  if (attr == nullptr)
    return EINVAL;
  // Nothing is set until it is asked for, so the whole thing starts empty.
  *attr = posix_spawnattr_t{};
  return 0;
#endif
}

} // namespace LIBC_NAMESPACE_DECL
