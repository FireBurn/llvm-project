//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of the GNU basename.
///
//===----------------------------------------------------------------------===//

#include "src/string/basename.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"

#ifdef LIBC_TARGET_OS_IS_ANDROID
#include "src/libgen/bionic_path.h"
#endif
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

#ifdef LIBC_TARGET_OS_IS_ANDROID

// bionic's symbol of this name is the POSIX one, which Android's binaries call.
// The GNU one is __gnu_basename.
LLVM_LIBC_FUNCTION(char *, basename, (const char *path)) {
  static LIBC_THREAD_LOCAL char buffer[PATH_MAX];
  return internal::copy_component(internal::posix_basename_of(path), buffer);
}

#else

// Unlike the POSIX version this never changes its argument, and a path ending
// in a slash has an empty last component.
LLVM_LIBC_FUNCTION(char *, basename, (const char *path)) {
  const char *last_slash = internal::strrchr_implementation(path, '/');
  return const_cast<char *>(last_slash ? last_slash + 1 : path);
}

#endif // LIBC_TARGET_OS_IS_ANDROID

} // namespace LIBC_NAMESPACE_DECL
