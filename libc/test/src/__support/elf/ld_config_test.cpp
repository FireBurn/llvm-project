//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the Android linker configuration reader.
///
//===----------------------------------------------------------------------===//

#include "src/__support/elf/ld_config.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::elf::LdConfigPaths;

static constexpr const char CONFIG[] =
    "# comment\n"
    "dir.system = /system/bin/\n"
    "dir.vendor = /vendor/bin/\n"
    "[system]\n"
    "namespace.default.search.paths = /system/${LIB}\n"
    "[vendor]\n"
    "namespace.default.isolated = false\n"
    "namespace.default.search.paths = /vendor/${LIB}\n"
    "namespace.default.permitted.paths = /data\n"
    "namespace.default.search.paths += /odm/${LIB}\n"
    "namespace.i18n.search.paths = /apex/i18n/${LIB}\n"
    "namespace.other.search.paths = /vendor/${LIB}\n";

static void read_config(LdConfigPaths &paths) {
  for (const char *p = CONFIG; *p != '\0'; ++p)
    paths.feed(*p);
  paths.finish();
}

TEST(LlvmLibcLdConfigTest, ListsEveryDirectoryOfTheProgramsSection) {
  char list[256];
  LdConfigPaths paths("/vendor/bin/hw/service", list, sizeof(list));
  read_config(paths);
  const char *expected = sizeof(void *) == 8
                             ? "/vendor/lib64:/odm/lib64:/apex/i18n/lib64"
                             : "/vendor/lib:/odm/lib:/apex/i18n/lib";
  ASSERT_STREQ(list, expected);
}

TEST(LlvmLibcLdConfigTest, ProgramInNoSectionHasNoDirectories) {
  char list[256];
  LdConfigPaths paths("/elsewhere/program", list, sizeof(list));
  read_config(paths);
  ASSERT_STREQ(list, "");
}

TEST(LlvmLibcLdConfigTest, DirectoryWhichDoesNotFitIsLeftOut) {
  char list[16];
  LdConfigPaths paths("/vendor/bin/service", list, sizeof(list));
  read_config(paths);
  ASSERT_STREQ(list, sizeof(void *) == 8 ? "/vendor/lib64" : "/vendor/lib");
}

TEST(LlvmLibcLdConfigTest, ProgramInAnApexHasAConfigurationOfItsOwn) {
  char out[128];
  ASSERT_TRUE(LIBC_NAMESPACE::elf::apex_ld_config(
      "/apex/com.android.adbd/bin/adbd", out, sizeof(out)));
  ASSERT_STREQ(out, "/linkerconfig/com.android.adbd/ld.config.txt");
  ASSERT_TRUE(LIBC_NAMESPACE::elf::apex_ld_config("/apex/name@3/bin/x", out,
                                                  sizeof(out)));
  ASSERT_STREQ(out, "/linkerconfig/name/ld.config.txt");
  ASSERT_FALSE(
      LIBC_NAMESPACE::elf::apex_ld_config("/system/bin/sh", out, sizeof(out)));
  ASSERT_FALSE(LIBC_NAMESPACE::elf::apex_ld_config(
      "/apex/com.android.adbd/bin/adbd", out, 16));
}
