//===-- Definition of __sF ------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Programs built against bionic from before Android 6 do not read the stdin,
/// stdout and stderr pointers: those names were macros for &__sF[0] to
/// &__sF[2], where each element is as large as bionic's FILE.
///
//===----------------------------------------------------------------------===//

#include "src/android/__sF.h"

#include "hdr/stdio_macros.h"
#include "src/__support/File/file_mode.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

#ifdef __LP64__
// The compiled-in size of bionic's FILE, which callers add to &__sF[0].
static_assert(sizeof(LinuxFile) == 152, "__sF elements must match bionic");
#else
#error "__sF is only supported on 64-bit targets"
#endif

namespace {
constexpr size_t STDIN_BUFFER_SIZE = 512;
constexpr size_t STDOUT_BUFFER_SIZE = 1024;
uint8_t stdin_stream_buffer[STDIN_BUFFER_SIZE];
uint8_t stdout_stream_buffer[STDOUT_BUFFER_SIZE];
} // anonymous namespace

// The same arguments as the streams of the other Linux targets.
LLVM_LIBC_VARIABLE(StandardStreams, __sF) = {
    {0, stdin_stream_buffer, STDIN_BUFFER_SIZE, _IOFBF, false,
     FileMode::READ_MODE, /*owned_file=*/false},
    {1, stdout_stream_buffer, STDOUT_BUFFER_SIZE, _IOFBF, false,
     FileMode::APPEND_MODE, /*owned_file=*/false,
     /*settle_buffer_mode=*/true},
    {2, nullptr, 0, _IONBF, false, FileMode::APPEND_MODE,
     /*owned_file=*/false},
};

} // namespace LIBC_NAMESPACE_DECL
