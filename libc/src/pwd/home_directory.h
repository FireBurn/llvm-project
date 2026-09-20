//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The home directory that a tilde stands for.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_PWD_HOME_DIRECTORY_H
#define LLVM_LIBC_SRC_PWD_HOME_DIRECTORY_H

#include "hdr/errno_macros.h"
#include "hdr/types/struct_passwd.h"
#include "src/__support/common.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/pwd/pwd_utils.h"
#include "src/stdlib/environ_internal.h"

namespace LIBC_NAMESPACE_DECL {
namespace pwd {

// The home directory of |user|, or of the caller, which is what HOME says,
// when the name is empty. The result is null if there is none, and may point
// into |buffer|. The only error is ENOMEM.
LIBC_INLINE ErrorOr<const char *> home_directory(const char *user,
                                                 ScopedDynamicBuffer &buffer) {
  if (*user == '\0')
    return internal::EnvironmentManager::get_instance().get("HOME");
  struct passwd entry;
  ErrorOr<bool> found = Error(ERANGE);
  while (!found.has_value() && found.error() == ERANGE) {
    if (!buffer.grow())
      return Error(ENOMEM);
    found = find_by_name(user, &entry, buffer.span());
  }
  if (found.has_value() && found.value())
    return entry.pw_dir;
  return nullptr;
}

} // namespace pwd
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_PWD_HOME_DIRECTORY_H
