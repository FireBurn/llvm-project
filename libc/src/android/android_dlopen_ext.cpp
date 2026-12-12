//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of android_dlopen_ext.
///
//===----------------------------------------------------------------------===//

#include "src/android/android_dlopen_ext.h"
#include "include/llvm-libc-macros/android-dlext-macros.h"
#include "src/__support/CPP/mutex.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dl_internal.h"
#include "src/dlfcn/dl_namespace.h"
#include "src/dlfcn/dlopen.h"

namespace LIBC_NAMESPACE_DECL {

// ANDROID_DLEXT_FORCE_LOAD is not supported: a second copy of a library
// already loaded is not made.
LLVM_LIBC_FUNCTION(void *, android_dlopen_ext,
                   (const char *filename, int flags,
                    const android_dlextinfo *extinfo)) {
  const ElfW(Addr) caller =
      reinterpret_cast<ElfW(Addr)>(__builtin_return_address(0));
  dl::Namespace *ns = nullptr;
  internal::OpenExtras extra;
  const uint64_t asked = extinfo == nullptr ? 0 : extinfo->flags;
  constexpr uint64_t RESERVED =
      ANDROID_DLEXT_RESERVED_ADDRESS | ANDROID_DLEXT_RESERVED_ADDRESS_HINT;
  constexpr uint64_t RELRO =
      ANDROID_DLEXT_WRITE_RELRO | ANDROID_DLEXT_USE_RELRO;
  constexpr uint64_t SUPPORTED =
      RESERVED | RELRO | ANDROID_DLEXT_USE_LIBRARY_FD |
      ANDROID_DLEXT_USE_LIBRARY_FD_OFFSET | ANDROID_DLEXT_USE_NAMESPACE |
      ANDROID_DLEXT_RESERVED_ADDRESS_RECURSIVE;
  if ((asked & ~SUPPORTED) != 0 || (asked & RELRO) == RELRO ||
      ((asked & ANDROID_DLEXT_USE_LIBRARY_FD_OFFSET) != 0 &&
       (asked & ANDROID_DLEXT_USE_LIBRARY_FD) == 0)) {
    dl::set_error("android_dlopen_ext does not support the requested flags");
    return nullptr;
  }
  if ((asked & ANDROID_DLEXT_USE_LIBRARY_FD) != 0) {
    extra.library_fd = extinfo->library_fd;
    if ((asked & ANDROID_DLEXT_USE_LIBRARY_FD_OFFSET) != 0)
      extra.library_fd_offset = extinfo->library_fd_offset;
  }
  if ((asked & RESERVED) != 0) {
    extra.reserved_address = extinfo->reserved_addr;
    extra.reserved_size = extinfo->reserved_size;
    extra.only_a_hint = (asked & ANDROID_DLEXT_RESERVED_ADDRESS) == 0;
    extra.recursive = (asked & ANDROID_DLEXT_RESERVED_ADDRESS_RECURSIVE) != 0;
  }
  if ((asked & RELRO) != 0) {
    extra.relro_fd = extinfo->relro_fd;
    extra.write_relro = (asked & ANDROID_DLEXT_WRITE_RELRO) != 0;
  }
  if ((asked & ANDROID_DLEXT_USE_NAMESPACE) != 0) {
    cpp::lock_guard lock(dl::dl_mutex);
    ns = reinterpret_cast<dl::Namespace *>(extinfo->library_namespace);
    if (ns == nullptr || !dl::valid_namespace(ns)) {
      dl::set_error("ANDROID_DLEXT_USE_NAMESPACE needs a namespace");
      return nullptr;
    }
  }
  return internal::dlopen_in(filename, flags, caller, ns, &extra);
}

} // namespace LIBC_NAMESPACE_DECL
