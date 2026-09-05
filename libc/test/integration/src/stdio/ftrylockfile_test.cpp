//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests ftrylockfile on a stream that another thread has locked
///
//===----------------------------------------------------------------------===//

#include "hdr/types/FILE.h"
#include "src/pthread/pthread_create.h"
#include "src/pthread/pthread_join.h"
#include "src/stdio/__fsetlocking.h"
#include "src/stdio/fclose.h"
#include "src/stdio/fopen.h"
#include "src/stdio/ftrylockfile.h"
#include "src/stdio/funlockfile.h"
#include "test/IntegrationTest/test.h"

#include <pthread.h>
#include <stdio_ext.h>

static int result_in_another_thread(::FILE *file) {
  pthread_t thread;
  void *result = nullptr;
  ASSERT_EQ(LIBC_NAMESPACE::pthread_create(
                &thread, nullptr,
                [](void *arg) -> void * {
                  auto *stream = static_cast<::FILE *>(arg);
                  int status = LIBC_NAMESPACE::ftrylockfile(stream);
                  if (status == 0)
                    LIBC_NAMESPACE::funlockfile(stream);
                  return status == 0 ? nullptr : arg;
                },
                file),
            0);
  ASSERT_EQ(LIBC_NAMESPACE::pthread_join(thread, &result), 0);
  return result == nullptr ? 0 : 1;
}

TEST_MAIN() {
  ::FILE *file = LIBC_NAMESPACE::fopen("/dev/null", "r");
  ASSERT_TRUE(file != nullptr);

  ASSERT_EQ(LIBC_NAMESPACE::ftrylockfile(file), 0);
  ASSERT_NE(result_in_another_thread(file), 0);
  LIBC_NAMESPACE::funlockfile(file);
  ASSERT_EQ(result_in_another_thread(file), 0);

  // A stream left to the caller to lock is one the caller locks with this.
  LIBC_NAMESPACE::__fsetlocking(file, FSETLOCKING_BYCALLER);
  ASSERT_EQ(LIBC_NAMESPACE::ftrylockfile(file), 0);
  ASSERT_NE(result_in_another_thread(file), 0);
  LIBC_NAMESPACE::funlockfile(file);

  ASSERT_EQ(LIBC_NAMESPACE::fclose(file), 0);
  return 0;
}
