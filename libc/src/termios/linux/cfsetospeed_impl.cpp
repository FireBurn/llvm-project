//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of cfsetospeed that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/termios/linux/cfsetospeed_impl.h"

#include "hdr/errno_macros.h"
#include "hdr/types/struct_termios.h"
#include "src/__support/common.h"
#include "src/__support/macros/null_check.h"
#include "src/termios/linux/speed_utils.h"

namespace LIBC_NAMESPACE_DECL {

namespace internal {

ErrorOr<int> cfsetospeed_impl(termios *t, speed_t speed) {
  LIBC_CRASH_ON_NULLPTR(t);
  constexpr speed_t NOT_SPEED_MASK = ~static_cast<speed_t>(CBAUD);
  speed_t encoded = encode_speed(speed);
  // A speed value is valid only if it is equal to one of the B<NN+> values.
  if ((encoded & NOT_SPEED_MASK) != 0)
    return Error(EINVAL);

  t->c_cflag = (t->c_cflag & NOT_SPEED_MASK) | encoded;
#ifdef __ANDROID__
  // As bionic: there is one speed, in the control flags.
  t->c_cflag = (t->c_cflag & ~static_cast<tcflag_t>(CBAUD)) | encoded;
#else
  t->c_ospeed = speed;
#endif
  return 0;
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
