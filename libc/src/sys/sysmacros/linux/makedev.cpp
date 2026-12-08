//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of makedev.
///
//===----------------------------------------------------------------------===//

#include "src/sys/sysmacros/makedev.h"
#include "hdr/types/dev_t.h"
#include "src/__support/OSUtil/linux/dev_encoding.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

// The header makes makedev a macro for gnu_dev_makedev. The function stays for
// programs linked before it did.
LLVM_LIBC_FUNCTION(dev_t, makedev, (unsigned int maj, unsigned int min)) {
  return internal::make_dev(maj, min);
}

} // namespace LIBC_NAMESPACE_DECL
