//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests that the major, minor and makedev functions, which only programs
/// linked before they became macros reach, agree with gnu_dev_*. The macro
/// header is left out, since it would rename the calls.
///
//===----------------------------------------------------------------------===//

#include "hdr/types/dev_t.h"
#include "src/sys/sysmacros/gnu_dev_major.h"
#include "src/sys/sysmacros/gnu_dev_makedev.h"
#include "src/sys/sysmacros/gnu_dev_minor.h"
#include "src/sys/sysmacros/major.h"
#include "src/sys/sysmacros/makedev.h"
#include "src/sys/sysmacros/minor.h"
#include "test/UnitTest/Test.h"

TEST(LlvmLibcSysmacrosLinkedNamesTest, MatchGnuDev) {
  constexpr unsigned int PARTS[] = {0u,     1u,      0xffu,    0x100u,
                                    0xfffu, 0x1000u, 0xfffffu, 0xffffffffu};
  for (unsigned int maj : PARTS) {
    for (unsigned int min : PARTS) {
      dev_t dev = LIBC_NAMESPACE::makedev(maj, min);
      EXPECT_EQ(dev, LIBC_NAMESPACE::gnu_dev_makedev(maj, min));
      EXPECT_EQ(LIBC_NAMESPACE::major(dev), maj);
      EXPECT_EQ(LIBC_NAMESPACE::minor(dev), min);
    }
  }
}
