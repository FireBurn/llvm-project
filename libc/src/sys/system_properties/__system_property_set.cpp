//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __system_property_set.
///
//===----------------------------------------------------------------------===//

#include "src/sys/system_properties/__system_property_set.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/sys/system_properties/property_store.h"

namespace LIBC_NAMESPACE_DECL {

using namespace system_properties;

LLVM_LIBC_FUNCTION(int, __system_property_set,
                   (const char *name, const char *value)) {
  auto result = set(name, value);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return *result;
}

} // namespace LIBC_NAMESPACE_DECL
