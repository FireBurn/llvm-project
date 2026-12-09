//===-- Implementation of fgets_unlocked
//-----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// fgets without taking the stream's lock.
///
//===----------------------------------------------------------------------===//

#include "src/stdio/fgets_unlocked.h"

#include "hdr/types/FILE.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/stdio/fgets.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(char *, fgets_unlocked,
                   (char *__restrict str, int count,
                    ::FILE *__restrict raw_stream)) {
  return internal::fgets_unlocked_impl(str, count, raw_stream);
}

} // namespace LIBC_NAMESPACE_DECL
