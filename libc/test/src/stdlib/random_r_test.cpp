//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for random_r and its relatives.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/struct_random_data.h"
#include "src/stdlib/initstate_r.h"
#include "src/stdlib/random.h"
#include "src/stdlib/random_r.h"
#include "src/stdlib/setstate_r.h"
#include "src/stdlib/srandom.h"
#include "src/stdlib/srandom_r.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

using LlvmLibcRandomRTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;

// What every implementation of this generator gives for a seed of one with a
// table of the usual size.
static constexpr int32_t SEEDED_WITH_ONE[] = {1804289383, 846930886, 1681692777,
                                              1714636915, 1957747793};

TEST_F(LlvmLibcRandomRTest, TheSequenceEveryoneElseGives) {
  alignas(int32_t) char table[128];
  random_data data = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(1, table, sizeof(table), &data), 0);
  for (int32_t expected : SEEDED_WITH_ONE) {
    int32_t value = 0;
    ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
    EXPECT_EQ(value, expected);
  }
}

TEST_F(LlvmLibcRandomRTest, AgreesWithRandom) {
  // random's own table is the usual size, so seed one the same way.
  LIBC_NAMESPACE::srandom(42);
  alignas(int32_t) char table[128];
  random_data data = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(42, table, sizeof(table), &data), 0);
  for (int i = 0; i < 100; ++i) {
    int32_t value = 0;
    ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
    EXPECT_EQ(static_cast<long>(value), LIBC_NAMESPACE::random());
  }
}

TEST_F(LlvmLibcRandomRTest, ReseedingRepeatsTheSequence) {
  alignas(int32_t) char table[64];
  random_data data = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(7, table, sizeof(table), &data), 0);
  int32_t first[8];
  for (int32_t &v : first)
    ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &v), 0);
  ASSERT_EQ(LIBC_NAMESPACE::srandom_r(7, &data), 0);
  for (int32_t v : first) {
    int32_t again = 0;
    ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &again), 0);
    EXPECT_EQ(again, v);
  }
}

TEST_F(LlvmLibcRandomRTest, TheSmallestTableIsACongruentialGenerator) {
  alignas(int32_t) char table[8];
  random_data data = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(1, table, sizeof(table), &data), 0);
  EXPECT_EQ(data.rand_type, 0);
  int32_t value = 0;
  ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
  EXPECT_EQ(value, 1103527590);
}

TEST_F(LlvmLibcRandomRTest, SetstateTakesATableUpWhereItWasLeft) {
  alignas(int32_t) char one[128];
  alignas(int32_t) char two[128];
  random_data data = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(1, one, sizeof(one), &data), 0);
  int32_t value = 0;
  ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
  EXPECT_EQ(value, SEEDED_WITH_ONE[0]);

  // Another table in the same structure, then back to the first. Leaving a
  // table by setstate_r is what records where it had got to.
  random_data other = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(2, two, sizeof(two), &other), 0);
  ASSERT_EQ(LIBC_NAMESPACE::setstate_r(two, &data), 0);
  ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
  ASSERT_EQ(LIBC_NAMESPACE::setstate_r(one, &data), 0);
  ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
  EXPECT_EQ(value, SEEDED_WITH_ONE[1]);
}

TEST_F(LlvmLibcRandomRTest, ATableTooSmallIsRefused) {
  alignas(int32_t) char table[4];
  random_data data = {};
  EXPECT_EQ(LIBC_NAMESPACE::initstate_r(1, table, sizeof(table), &data), -1);
  ASSERT_ERRNO_EQ(EINVAL);
}

TEST_F(LlvmLibcRandomRTest, AStructureNeverSetUpIsRefused) {
  random_data data = {};
  int32_t value = 0;
  EXPECT_EQ(LIBC_NAMESPACE::random_r(&data, &value), -1);
  ASSERT_ERRNO_EQ(EINVAL);
  EXPECT_EQ(LIBC_NAMESPACE::srandom_r(1, &data), -1);
  ASSERT_ERRNO_EQ(EINVAL);
  EXPECT_EQ(LIBC_NAMESPACE::random_r(nullptr, &value), -1);
  ASSERT_ERRNO_EQ(EINVAL);
  EXPECT_EQ(LIBC_NAMESPACE::random_r(&data, nullptr), -1);
  ASSERT_ERRNO_EQ(EINVAL);
}

TEST_F(LlvmLibcRandomRTest, SetstateRefusesATableNothingWroteTo) {
  alignas(int32_t) char table[128];
  alignas(int32_t) char junk[128];
  for (char &c : junk)
    c = static_cast<char>(0x7f);
  random_data data = {};
  ASSERT_EQ(LIBC_NAMESPACE::initstate_r(1, table, sizeof(table), &data), 0);
  EXPECT_EQ(LIBC_NAMESPACE::setstate_r(junk, &data), -1);
  ASSERT_ERRNO_EQ(EINVAL);
  // The generator it had is still there.
  int32_t value = 0;
  ASSERT_EQ(LIBC_NAMESPACE::random_r(&data, &value), 0);
  EXPECT_EQ(value, SEEDED_WITH_ONE[0]);
}
