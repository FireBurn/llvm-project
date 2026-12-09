//===-- Implementation header for __sF ------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID___SF_H
#define LLVM_LIBC_SRC_ANDROID___SF_H

#include "src/__support/File/linux/file.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// stdin, stdout and stderr, in that order.
using StandardStreams = LinuxFile[3];
extern StandardStreams __sF;

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID___SF_H
