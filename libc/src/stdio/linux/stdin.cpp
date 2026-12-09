//===--- Definition of Linux stdin ----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/stdio/stdin.h"

#include "hdr/types/FILE.h"
#include "src/__support/File/file_mode.h"

#ifdef LIBC_FULL_BUILD

#ifdef LIBC_COPT_STDIO_IN_SF
#include "src/android/__sF.h"
#endif
#include "src/__support/File/linux/file.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

#ifdef LIBC_COPT_STDIO_IN_SF

LLVM_LIBC_VARIABLE(FILE *, stdin) = reinterpret_cast<FILE *>(&__sF[0].file);

#else

constexpr size_t STDIN_BUFFER_SIZE = 512;
uint8_t stdin_buffer[STDIN_BUFFER_SIZE];
static LinuxFile StdIn(0, stdin_buffer, STDIN_BUFFER_SIZE, _IOFBF, false,
                       FileMode::READ_MODE, /*owned_file=*/false);

LLVM_LIBC_VARIABLE(FILE *, stdin) = reinterpret_cast<FILE *>(&StdIn);

#endif // LIBC_COPT_STDIO_IN_SF

} // namespace LIBC_NAMESPACE_DECL

#else // overlay mode

extern "C" FILE *stdin;

#endif // LIBC_FULL_BUILD
