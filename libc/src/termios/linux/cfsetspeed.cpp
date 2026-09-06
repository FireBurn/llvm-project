//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of cfsetspeed
///
//===----------------------------------------------------------------------===//

#include "src/termios/cfsetspeed.h"

#include "hdr/types/speed_t.h"
#include "hdr/types/struct_termios.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/null_check.h"
#include "src/termios/linux/cfsetispeed_impl.h"
#include "src/termios/linux/cfsetospeed_impl.h"

namespace LIBC_NAMESPACE_DECL {

// Sets both speeds at once, which is what a caller wants nearly every time
// and is why BSD added it. Either failing leaves the other set, the same as
// setting the two separately would.
LLVM_LIBC_FUNCTION(int, cfsetspeed, (struct termios * t, speed_t speed)) {
  LIBC_CRASH_ON_NULLPTR(t);
  auto result = internal::cfsetospeed_impl(t, speed);
  if (result)
    result = internal::cfsetispeed_impl(t, speed);
  if (!result) {
    libc_errno = result.error();
    return -1;
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
