//===-- Implementation header of dlopen -------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_DLFCN_DLOPEN_H
#define LLVM_LIBC_SRC_DLFCN_DLOPEN_H

#include "hdr/types/size_t.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dl_namespace.h"

namespace LIBC_NAMESPACE_DECL {

void *dlopen(const char *, int);

namespace internal {
struct OpenExtras {
  // Loads from this open file rather than looking for the path, or -1.
  int library_fd = -1;
  long long library_fd_offset = 0;
  // Memory to load into, or null. With `recursive`, the dependencies which
  // had to be loaded too go in after the object.
  void *reserved_address = nullptr;
  size_t reserved_size = 0;
  bool only_a_hint = false;
  bool recursive = false;
  // Where to share the relocated read-only data, or -1.
  int relro_fd = -1;
  bool write_relro = false;
};
void *dlopen_impl(const char *path, int mode);

// The same for the code at `caller`, opening in `ns`, or in the namespace of
// whatever `caller` is in when that is null.
// `extra` is what android_dlopen_ext asks for on top, or null.
void *dlopen_in(const char *path, int mode, ElfW(Addr) caller,
                dl::Namespace *ns, const OpenExtras *extra = nullptr);
} // namespace internal

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_DLFCN_DLOPEN_H
