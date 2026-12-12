//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of dirname.
///
//===----------------------------------------------------------------------===//

#include "src/libgen/dirname.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"

#ifdef LIBC_TARGET_OS_IS_ANDROID
#include "src/libgen/bionic_path.h"
#endif

namespace LIBC_NAMESPACE_DECL {

#ifdef LIBC_TARGET_OS_IS_ANDROID

LLVM_LIBC_FUNCTION(char *, dirname, (char *path)) {
  static LIBC_THREAD_LOCAL char buffer[PATH_MAX];
  return internal::copy_component(internal::posix_dirname_of(path), buffer);
}

#else

LLVM_LIBC_FUNCTION(char *, dirname, (char *path)) {
  if (path == nullptr || path[0] == '\0')
    return const_cast<char *>(".");

  cpp::string_view sv(path);
  size_t last_non_slash = sv.find_last_not_of('/');

  if (last_non_slash == cpp::string_view::npos)
    return const_cast<char *>("/");

  size_t last_slash = sv.substr(0, last_non_slash).find_last_of('/');

  if (last_slash == cpp::string_view::npos)
    return const_cast<char *>(".");

  cpp::string_view dir_sv = sv.substr(0, last_slash);
  size_t dir_last_non_slash = dir_sv.find_last_not_of('/');

  if (dir_last_non_slash == cpp::string_view::npos) {
    path[1] = '\0';
    return path;
  }

  path[dir_last_non_slash + 1] = '\0';
  return path;
}

#endif // LIBC_TARGET_OS_IS_ANDROID

} // namespace LIBC_NAMESPACE_DECL
