//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of __system_properties_zygote_reload.
///
//===----------------------------------------------------------------------===//

#include "src/sys/system_properties/__system_properties_zygote_reload.h"
#include "hdr/errno_macros.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/stdlib/environ_internal.h"
#include "src/sys/system_properties/property_store.h"

namespace LIBC_NAMESPACE_DECL {

using namespace system_properties;

LLVM_LIBC_FUNCTION(int, __system_properties_zygote_reload, (void)) {
  state().appcompat_override.store(AppcompatOverride::ON,
                                   cpp::MemoryOrder::RELAXED);
  // The apps the zygote starts inherit the setting through their environment.
  if (internal::EnvironmentManager::get_instance().set(APPCOMPAT_ENV, "1",
                                                       /*overwrite=*/true) !=
      0) {
    libc_errno = ENOMEM;
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
