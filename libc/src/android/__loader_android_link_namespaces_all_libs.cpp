//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __loader_android_link_namespaces_all_libs, which the
/// Android libdl calls in the loader.
///
//===----------------------------------------------------------------------===//

#include "src/android/__loader_android_link_namespaces_all_libs.h"
#include "hdr/types/android_dlextinfo.h"
#include "src/__support/CPP/mutex.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/dlfcn/dl_internal.h"
#include "src/dlfcn/dl_namespace.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(bool, __loader_android_link_namespaces_all_libs,
                   (struct android_namespace_t * from,
                    struct android_namespace_t *to)) {
  cpp::lock_guard lock(dl::dl_mutex);
  return dl::link_namespaces(reinterpret_cast<dl::Namespace *>(from),
                             reinterpret_cast<dl::Namespace *>(to),
                             /*sonames=*/nullptr);
}

} // namespace LIBC_NAMESPACE_DECL
