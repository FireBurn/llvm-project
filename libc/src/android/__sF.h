//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __sF.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID___SF_H
#define LLVM_LIBC_SRC_ANDROID___SF_H

#include "hdr/types/size_t.h"
#include "src/__support/File/linux/file.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// The size of FILE in bionic, which is the stride that callers were built with.
LIBC_INLINE_VAR constexpr size_t BIONIC_FILE_SIZE = 152;

struct StandardStream {
  LinuxFile file;
  char padding[BIONIC_FILE_SIZE - sizeof(LinuxFile)] = {};
};
static_assert(sizeof(StandardStream) == BIONIC_FILE_SIZE,
              "elements of __sF must match bionic");

// stdin, stdout and stderr, in that order.
using StandardStreams = StandardStream[3];
extern StandardStreams __sF;

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID___SF_H
