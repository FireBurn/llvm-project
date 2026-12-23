//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __loader_android_link_namespaces_all_libs.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID_LOADER_ANDROID_LINK_NAMESPACES_ALL_LIBS_H
#define LLVM_LIBC_SRC_ANDROID_LOADER_ANDROID_LINK_NAMESPACES_ALL_LIBS_H

#include "hdr/types/android_dlextinfo.h"
#include "src/__support/macros/config.h"

struct android_namespace_t;

namespace LIBC_NAMESPACE_DECL {

bool __loader_android_link_namespaces_all_libs(struct android_namespace_t *from,
                                               struct android_namespace_t *to);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID_LOADER_ANDROID_LINK_NAMESPACES_ALL_LIBS_H
