//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of strerrordesc_np.
///
//===----------------------------------------------------------------------===//

#include "src/string/strerrordesc_np.h"
#include "src/__support/StringUtil/error_to_string.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(const char *, strerrordesc_np, (int err_num)) {
  auto description = try_get_error_description(err_num);
  // The descriptions are stored with their terminator.
  return description ? description->data() : nullptr;
}

} // namespace LIBC_NAMESPACE_DECL
