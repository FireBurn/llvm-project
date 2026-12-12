//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for setlinebuf
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_STDIO_SETLINEBUF_H
#define LLVM_LIBC_SRC_STDIO_SETLINEBUF_H

#include "hdr/types/FILE.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/os.h"

namespace LIBC_NAMESPACE_DECL {

#ifdef LIBC_TARGET_OS_IS_ANDROID
int setlinebuf(::FILE *stream);
#else
void setlinebuf(::FILE *stream);
#endif

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_STDIO_SETLINEBUF_H
