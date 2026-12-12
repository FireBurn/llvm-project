//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Test for the handle of a thread that was never started.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "src/pthread/pthread_detach.h"
#include "src/pthread/pthread_join.h"
#include "test/IntegrationTest/test.h"

TEST_MAIN() {
  // Bionic answers ESRCH, and Android's services rely on it.
  void *retval = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(0, &retval), ESRCH);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_detach(0), ESRCH);
  return 0;
}
