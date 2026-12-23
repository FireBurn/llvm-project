//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __loader_dlopen, which the Android libdl calls in the
/// loader.
///
//===----------------------------------------------------------------------===//

#include "src/android/__loader_dlopen.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dlopen.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(void *, __loader_dlopen,
                   (const char *filename, int flags, const void *caller)) {
  return internal::dlopen_in(filename, flags,
                             reinterpret_cast<ElfW(Addr)>(caller), nullptr);
}

} // namespace LIBC_NAMESPACE_DECL
