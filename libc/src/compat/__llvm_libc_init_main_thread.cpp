//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __llvm_libc_init_main_thread
///
//===----------------------------------------------------------------------===//

#include "src/compat/__llvm_libc_init_main_thread.h"

#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/compat/init_main_thread.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, __llvm_libc_init_main_thread, (void)) {
  return internal::init_main_thread();
}

} // namespace LIBC_NAMESPACE_DECL
