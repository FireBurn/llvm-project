//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of cfgetispeed.
///
//===----------------------------------------------------------------------===//

#include "src/termios/cfgetispeed.h"
#include "hdr/types/speed_t.h"
#include "hdr/types/struct_termios.h"
#include "hdr/termios_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/null_check.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(speed_t, cfgetispeed, (const termios *t)) {
  LIBC_CRASH_ON_NULLPTR(t);
#ifdef __ANDROID__
  return t->c_cflag & CBAUD;
#else
  return t->c_ispeed;
#endif
}

} // namespace LIBC_NAMESPACE_DECL
