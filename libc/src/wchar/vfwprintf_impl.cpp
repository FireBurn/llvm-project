//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of vfwprintf that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/wchar/vfwprintf_impl.h"

#include "hdr/errno_macros.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/types/size_t.h"
#include "hdr/types/wchar_t.h"
#include "src/__support/CPP/limits.h"
#include "src/__support/File/file.h"
#include "src/__support/arg_list.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/printf_core/core_structs.h"
#include "src/__support/printf_core/error_mapper.h"
#include "src/__support/printf_core/printf_main.h"
#include "src/__support/printf_core/writer.h"

namespace LIBC_NAMESPACE_DECL {

namespace internal {

ErrorOr<int> vfwprintf_impl(::FILE *__restrict stream,
                            const wchar_t *__restrict format, va_list vlist) {
  // The first pass has no room to write to and only gives the length.
  internal::ArgList measured(vlist);
  auto measure = printf_core::make_drop_overflow_writer<wchar_t>(nullptr, 0);
  auto length = printf_core::printf_main(&measure, format, measured);
  if (!length.has_value())
    return Error(printf_core::internal_error_to_errno(length.error()));
  if (length.value() > static_cast<size_t>(cpp::numeric_limits<int>::max()))
    return Error(
        printf_core::internal_error_to_errno(-printf_core::OVERFLOW_ERROR));
  const size_t count = length.value();
  auto *wide =
      reinterpret_cast<wchar_t *>(malloc((count + 1) * sizeof(wchar_t)));
  if (wide == nullptr)
    return Error(ENOMEM);
  internal::ArgList args(vlist);
  auto writer = printf_core::make_drop_overflow_writer(wide, count);
  auto written = printf_core::printf_main(&writer, format, args);
  if (!written.has_value()) {
    free(wide);
    return Error(printf_core::internal_error_to_errno(written.error()));
  }

  // The stream's wide path takes the orientation, and refuses a stream
  // already given to bytes.
  auto *file = reinterpret_cast<File *>(stream);
  FileIOResult result = file->write(wide, count);
  free(wide);
  if (result.has_error())
    return Error(result.error);
  if (result.value < count)
    return Error(EIO);
  return static_cast<int>(count);
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
