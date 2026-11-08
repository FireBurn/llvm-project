//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the system property functions.
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/system_properties_macros.h"
#include "hdr/time_macros.h"
#include "hdr/types/struct_timespec.h"
#include "src/__support/libc_errno.h"
#include "src/stdlib/getenv.h"
#include "src/string/strcmp.h"
#include "src/string/strlen.h"
#include "src/sys/system_properties/__system_properties_init.h"
#include "src/sys/system_properties/__system_properties_zygote_reload.h"
#include "src/sys/system_properties/__system_property_add.h"
#include "src/sys/system_properties/__system_property_area_init.h"
#include "src/sys/system_properties/__system_property_area_serial.h"
#include "src/sys/system_properties/__system_property_find.h"
#include "src/sys/system_properties/__system_property_find_nth.h"
#include "src/sys/system_properties/__system_property_foreach.h"
#include "src/sys/system_properties/__system_property_get.h"
#include "src/sys/system_properties/__system_property_read.h"
#include "src/sys/system_properties/__system_property_read_callback.h"
#include "src/sys/system_properties/__system_property_serial.h"
#include "src/sys/system_properties/__system_property_set.h"
#include "src/sys/system_properties/__system_property_set_filename.h"
#include "src/sys/system_properties/__system_property_update.h"
#include "src/sys/system_properties/__system_property_wait.h"
#include "src/sys/system_properties/__system_property_wait_any.h"
#include "src/sys/system_properties/property_area.h"
#include "src/unistd/unlink.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

#include <stdint.h>

using LlvmLibcSystemPropertiesTest = LIBC_NAMESPACE::testing::ErrnoCheckingTest;

static int added(const char *name, const char *value) {
  return LIBC_NAMESPACE::__system_property_add(
      name, static_cast<unsigned>(LIBC_NAMESPACE::strlen(name)), value,
      static_cast<unsigned>(LIBC_NAMESPACE::strlen(value)));
}

static int properties_counted;
static void count(const prop_info *, void *cookie) {
  ++*static_cast<int *>(cookie);
  ++properties_counted;
}

namespace {

struct Seen {
  char name[64];
  char value[256];
  uint32_t serial;
};

} // anonymous namespace

static void remember(void *cookie, const char *name, const char *value,
                     uint32_t serial) {
  Seen *seen = static_cast<Seen *>(cookie);
  size_t i = 0;
  for (; name[i] != '\0' && i < 63; ++i)
    seen->name[i] = name[i];
  seen->name[i] = '\0';
  for (i = 0; value[i] != '\0' && i < 255; ++i)
    seen->value[i] = value[i];
  seen->value[i] = '\0';
  seen->serial = serial;
}

// One test, as the area is process wide and a second one could not make it
// again.
TEST_F(LlvmLibcSystemPropertiesTest, AreaOfProperties) {
  const char *path = libc_make_test_file_path("properties_area");
  ASSERT_EQ(LIBC_NAMESPACE::__system_property_set_filename(path), 0);
  ASSERT_EQ(LIBC_NAMESPACE::__system_property_area_init(), 0);

  EXPECT_TRUE(LIBC_NAMESPACE::__system_property_find("ro.build.id") == nullptr);
  char value[PROP_VALUE_MAX];
  value[0] = 'x';
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_get("ro.build.id", value), 0);
  EXPECT_EQ(value[0], '\0');

  const uint32_t area_before = LIBC_NAMESPACE::__system_property_area_serial();
  ASSERT_EQ(added("ro.build.id", "TQ3A"), 0);
  ASSERT_EQ(added("ro.build.version.sdk", "34"), 0);
  ASSERT_EQ(added("sys.boot_completed", "0"), 0);
  ASSERT_EQ(added("persist.sys.locale", "en-GB"), 0);
  EXPECT_NE(LIBC_NAMESPACE::__system_property_area_serial(), area_before);

  EXPECT_EQ(LIBC_NAMESPACE::__system_property_get("ro.build.id", value), 4);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "TQ3A"), 0);
  EXPECT_EQ(
      LIBC_NAMESPACE::__system_property_get("ro.build.version.sdk", value), 2);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "34"), 0);

  // A name that is a prefix of another is a property of its own only if it
  // was added.
  EXPECT_TRUE(LIBC_NAMESPACE::__system_property_find("ro.build") == nullptr);
  EXPECT_TRUE(LIBC_NAMESPACE::__system_property_find("ro.build.version") ==
              nullptr);

  const prop_info *id = LIBC_NAMESPACE::__system_property_find("ro.build.id");
  ASSERT_TRUE(id != nullptr);
  char name[PROP_NAME_MAX + 64];
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_read(id, name, value), 4);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(name, "ro.build.id"), 0);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "TQ3A"), 0);

  Seen seen = {};
  LIBC_NAMESPACE::__system_property_read_callback(id, remember, &seen);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(seen.name, "ro.build.id"), 0);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(seen.value, "TQ3A"), 0);
  EXPECT_EQ(seen.serial >> 24, 4u);

  // Adding what is there already is refused, and says so.
  EXPECT_EQ(added("ro.build.id", "other"), -1);
  ASSERT_ERRNO_EQ(EEXIST);
  EXPECT_EQ(added("", "empty"), -1);
  ASSERT_ERRNO_EQ(EINVAL);
  // A value too long for a property that can change.
  char long_value[200];
  for (size_t i = 0; i < sizeof(long_value) - 1; ++i)
    long_value[i] = 'v';
  long_value[sizeof(long_value) - 1] = '\0';
  EXPECT_EQ(added("sys.too_long", long_value), -1);
  ASSERT_ERRNO_EQ(EINVAL);

  int walked = 0;
  properties_counted = 0;
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_foreach(count, &walked), 0);
  EXPECT_EQ(walked, 4);
  EXPECT_TRUE(LIBC_NAMESPACE::__system_property_find_nth(3) != nullptr);
  EXPECT_TRUE(LIBC_NAMESPACE::__system_property_find_nth(4) == nullptr);

  // A read only property may have a value of any length, which only the
  // callback can read in full.
  ASSERT_EQ(added("ro.long", long_value), 0);
  const prop_info *longer = LIBC_NAMESPACE::__system_property_find("ro.long");
  ASSERT_TRUE(longer != nullptr);
  LIBC_NAMESPACE::__system_property_read_callback(longer, remember, &seen);
  EXPECT_EQ(LIBC_NAMESPACE::strlen(seen.value), size_t(199));
  EXPECT_EQ(seen.serial >> 24,
            static_cast<uint32_t>(LIBC_NAMESPACE::strlen(
                "Must use __system_property_read_callback() to read")));
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_read(longer, nullptr, value),
            int(LIBC_NAMESPACE::strlen(
                "Must use __system_property_read_callback() to read")));

  // A change moves the serial of the property and the area on.
  const prop_info *boot =
      LIBC_NAMESPACE::__system_property_find("sys.boot_completed");
  ASSERT_TRUE(boot != nullptr);
  const uint32_t serial_before = LIBC_NAMESPACE::__system_property_serial(boot);
  const uint32_t area_serial = LIBC_NAMESPACE::__system_property_area_serial();
  ASSERT_EQ(LIBC_NAMESPACE::__system_property_update(
                const_cast<prop_info *>(boot), "1", 1),
            0);
  EXPECT_NE(LIBC_NAMESPACE::__system_property_serial(boot), serial_before);
  EXPECT_NE(LIBC_NAMESPACE::__system_property_area_serial(), area_serial);
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_get("sys.boot_completed", value),
            1);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "1"), 0);
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_update(
                const_cast<prop_info *>(boot), long_value, 199),
            -1);
  ASSERT_ERRNO_EQ(EINVAL);

  // Waiting for something that has already happened returns at once. For
  // what has not, it gives up after the time asked for.
  uint32_t newer = 0;
  EXPECT_TRUE(LIBC_NAMESPACE::__system_property_wait(boot, serial_before,
                                                     &newer, nullptr));
  EXPECT_NE(newer, serial_before);
  const struct timespec brief = {0, 20 * 1000 * 1000};
  EXPECT_FALSE(
      LIBC_NAMESPACE::__system_property_wait(boot, newer, &newer, &brief));
  EXPECT_NE(LIBC_NAMESPACE::__system_property_wait_any(area_serial),
            area_serial);
  // An odd serial of the area is a serial like any other.
  const uint32_t before_add = LIBC_NAMESPACE::__system_property_area_serial();
  ASSERT_EQ(added("sys.another", "1"), 0);
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_wait_any(before_add),
            before_add + 1);
  const uint32_t between = LIBC_NAMESPACE::__system_property_area_serial();
  ASSERT_EQ(added("sys.one_more", "1"), 0);
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_wait_any(between), between + 1);

  // A name is cut to what the caller has room for.
  const char *long_name = "sys.a_name_that_is_longer_than_thirty_two_bytes";
  ASSERT_EQ(added(long_name, "1"), 0);
  const prop_info *named = LIBC_NAMESPACE::__system_property_find(long_name);
  ASSERT_TRUE(named != nullptr);
  char short_name[PROP_NAME_MAX];
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_read(named, short_name, value),
            1);
  EXPECT_EQ(LIBC_NAMESPACE::strlen(short_name), size_t(PROP_NAME_MAX - 1));

  // The zygote turns the overrides on, after which a property reads as its
  // ro.appcompat_override. twin where there is one, and the apps it starts
  // inherit the setting.
  ASSERT_EQ(added("ro.appcompat_override.ro.build.id", "OVERRIDDEN"), 0);
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_get("ro.build.id", value), 4);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "TQ3A"), 0);
  EXPECT_TRUE(LIBC_NAMESPACE::getenv("BIONIC_APPCOMPAT_OVERRIDE") == nullptr);
  EXPECT_EQ(LIBC_NAMESPACE::__system_properties_zygote_reload(), 0);
  EXPECT_TRUE(LIBC_NAMESPACE::getenv("BIONIC_APPCOMPAT_OVERRIDE") != nullptr);
  EXPECT_EQ(LIBC_NAMESPACE::__system_property_get("ro.build.id", value), 10);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "OVERRIDDEN"), 0);
  EXPECT_EQ(
      LIBC_NAMESPACE::__system_property_get("ro.build.version.sdk", value), 2);
  EXPECT_EQ(LIBC_NAMESPACE::strcmp(value, "34"), 0);

  EXPECT_EQ(LIBC_NAMESPACE::__system_properties_init(), 0);
  LIBC_NAMESPACE::unlink(path);
}

TEST(LlvmLibcSystemPropertiesTest, ServiceProtocolConstants) {
  EXPECT_EQ(PROP_MSG_SETPROP2, 0x00020001);
  EXPECT_EQ(PROP_ERROR_READ_ONLY_PROPERTY, 0x000B);
  EXPECT_EQ(PROP_ERROR_INVALID_NAME, 0x0010);
  EXPECT_EQ(PROP_ERROR_INVALID_VALUE, 0x0014);
  EXPECT_EQ(PROP_ERROR_SET_FAILED, 0x0024);
  EXPECT_STREQ(PROP_DIRNAME, "/dev/__properties__");
}

// MSG_SETPROP2 carries the name's length, so a long name must reach the
// service. No service listens here: the call fails on the connection, not on
// the name.
TEST_F(LlvmLibcSystemPropertiesTest, LongNamesAreNotRejectedBeforeTheService) {
  const char *name =
      "cache_key.bluetooth.bluetooth_adapter_get_profile_connection_state";
  ASSERT_GE(LIBC_NAMESPACE::strlen(name), size_t(32));
  libc_errno = 0;
  ASSERT_EQ(LIBC_NAMESPACE::__system_property_set(name, "1"), -1);
  ASSERT_NE(static_cast<int>(libc_errno), EINVAL);
  libc_errno = 0;
  ASSERT_EQ(LIBC_NAMESPACE::__system_property_set("", "1"), -1);
  ASSERT_ERRNO_EQ(EINVAL);
}

// The nodes of a level are in the order that Android's own programs expect:
// shorter names to the left, then by their bytes.
TEST(LlvmLibcSystemPropertiesTest, OrderOfTheTrie) {
  namespace sp = LIBC_NAMESPACE::system_properties;
  alignas(sp::Area) static char memory[sp::AREA_SIZE];
  auto *area = reinterpret_cast<sp::Area *>(memory);
  area->init();
  const char *const names[] = {"mm", "z", "nn", "aa"};
  for (const char *name : names)
    ASSERT_TRUE(area->add(name, LIBC_NAMESPACE::strlen(name), "1", 1));
  char order[8] = {};
  size_t n = 0;
  area->foreach (
      [&](const sp::PropInfo *info) { order[n++] = info->name()[0]; });
  EXPECT_STREQ(order, "zamn");
}
