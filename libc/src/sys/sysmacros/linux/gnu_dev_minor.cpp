//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of gnu_dev_minor.
///
//===----------------------------------------------------------------------===//

#include "src/sys/sysmacros/gnu_dev_minor.h"

#include "hdr/types/dev_t.h"
#include "src/__support/OSUtil/linux/dev_encoding.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(unsigned int, gnu_dev_minor, (dev_t dev)) {
  return internal::dev_minor(dev);
}

} // namespace LIBC_NAMESPACE_DECL
