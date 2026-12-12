//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Android programs pass string literals to basename and dirname: bionic's
/// leave the argument alone and answer from a buffer of the calling thread.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_LIBGEN_BIONIC_PATH_H
#define LLVM_LIBC_SRC_LIBGEN_BIONIC_PATH_H

#include "hdr/errno_macros.h"
#include "hdr/limits_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

LIBC_INLINE char *copy_component(cpp::string_view part,
                                 char (&buffer)[PATH_MAX]) {
  if (part.size() >= PATH_MAX) {
    libc_errno = ENAMETOOLONG;
    return nullptr;
  }
  for (size_t i = 0; i < part.size(); ++i)
    buffer[i] = part[i];
  buffer[part.size()] = '\0';
  return buffer;
}

LIBC_INLINE cpp::string_view posix_basename_of(const char *path) {
  if (path == nullptr || path[0] == '\0')
    return ".";
  cpp::string_view sv(path);
  size_t last = sv.find_last_not_of('/');
  if (last == cpp::string_view::npos)
    return "/";
  size_t slash = sv.substr(0, last).find_last_of('/');
  size_t start = slash == cpp::string_view::npos ? 0 : slash + 1;
  return sv.substr(start, last + 1 - start);
}

LIBC_INLINE cpp::string_view posix_dirname_of(const char *path) {
  if (path == nullptr || path[0] == '\0')
    return ".";
  cpp::string_view sv(path);
  size_t last = sv.find_last_not_of('/');
  if (last == cpp::string_view::npos)
    return "/";
  size_t slash = sv.substr(0, last).find_last_of('/');
  if (slash == cpp::string_view::npos)
    return ".";
  size_t end = sv.substr(0, slash).find_last_not_of('/');
  if (end == cpp::string_view::npos)
    return "/";
  return sv.substr(0, end + 1);
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_LIBGEN_BIONIC_PATH_H
