//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of major.
///
//===----------------------------------------------------------------------===//

#include "src/sys/sysmacros/major.h"
#include "hdr/types/dev_t.h"
#include "src/__support/OSUtil/linux/dev_encoding.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// The header makes major a macro for gnu_dev_major. The function stays for
// programs linked before it did.
LLVM_LIBC_FUNCTION(unsigned int, major, (dev_t dev)) {
  return internal::dev_major(dev);
}

} // namespace LIBC_NAMESPACE_DECL
