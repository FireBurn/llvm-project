//===-- Implementation of fgets -------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/stdio/fgets.h"

#include "hdr/types/FILE.h"
#include "src/__support/File/file.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdio/generic/fgets_unlocked_impl.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, fgets,
                   (char *__restrict str, int count,
                    ::FILE *__restrict raw_stream)) {
  File::FileLock lock(
      reinterpret_cast<LIBC_NAMESPACE::File *__restrict>(raw_stream));
  auto line = internal::fgets_unlocked_impl(str, count, raw_stream);
  if (!line) {
    libc_errno = line.error();
    return nullptr;
  }
  return line.value();
}

} // namespace LIBC_NAMESPACE_DECL
