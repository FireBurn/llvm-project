//===----------------------------------------------------------------------===//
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

#include "hdr/stdint_proxy.h"
#include "hdr/stdio_macros.h"
#include "src/__support/File/file_mode.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

static constexpr size_t STDIN_BUFFER_SIZE = 512;
static constexpr size_t STDOUT_BUFFER_SIZE = 1024;
static uint8_t stdin_stream_buffer[STDIN_BUFFER_SIZE];
static uint8_t stdout_stream_buffer[STDOUT_BUFFER_SIZE];

// The same arguments as the streams of the other Linux targets.
LLVM_LIBC_VARIABLE(StandardStreams, __sF) = {
    {LinuxFile(0, stdin_stream_buffer, STDIN_BUFFER_SIZE, _IOFBF,
               /*owned=*/false, FileMode::READ_MODE, /*owned_file=*/false)},
    {LinuxFile(1, stdout_stream_buffer, STDOUT_BUFFER_SIZE,
               FileMode::APPEND_MODE)},
    {LinuxFile(2, nullptr, 0, _IONBF, /*owned=*/false, FileMode::APPEND_MODE,
               /*owned_file=*/false)},
};

} // namespace LIBC_NAMESPACE_DECL
