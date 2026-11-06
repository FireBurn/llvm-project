//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __system_property_read.
///
//===----------------------------------------------------------------------===//

#include "src/sys/system_properties/__system_property_read.h"
#include "hdr/system_properties_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/algorithm.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/sys/system_properties/property_store.h"

namespace LIBC_NAMESPACE_DECL {

using namespace system_properties;

LLVM_LIBC_FUNCTION(int, __system_property_read,
                   (const prop_info *info, char *name, char *value)) {
  const PropInfo *property = reinterpret_cast<const PropInfo *>(info);
  if (name != nullptr) {
    // The caller has room for PROP_NAME_MAX bytes, but a name can be longer.
    const size_t length = cpp::min(internal::string_length(property->name()),
                                   static_cast<size_t>(PROP_NAME_MAX - 1));
    inline_memcpy(name, property->name(), length);
    name[length] = '\0';
  }
  return static_cast<int>(read_value(property, value));
}

} // namespace LIBC_NAMESPACE_DECL
