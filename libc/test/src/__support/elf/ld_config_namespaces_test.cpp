//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for namespaces in the linker configuration.
///
//===----------------------------------------------------------------------===//

#include "src/__support/elf/ld_config_namespaces.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::elf::NamespaceConfig;

static constexpr const char CONFIG[] =
    "dir.vendor = /vendor/bin/\n"
    "[other]\n"
    "namespace.default.isolated = true\n"
    "[vendor]\n"
    "additional.namespaces = system,vndk\n"
    "namespace.default.search.paths = /odm/lib\n"
    "namespace.default.search.paths += /vendor/lib\n"
    "namespace.default.links = system,vndk\n"
    "namespace.default.link.system.shared_libs = libc.so\n"
    "namespace.default.link.system.shared_libs += libm.so\n"
    "namespace.default.link.vndk.allow_all_shared_libs = true\n"
    "namespace.system.isolated = true\n"
    "namespace.system.visible = true\n"
    "namespace.system.permitted.paths = /system";

static bool read_config(NamespaceConfig &config) {
  for (const char *p = CONFIG; *p != '\0'; ++p)
    config.feed(*p);
  return config.finish();
}

TEST(LlvmLibcLdConfigNamespacesTest, ReadsNamespacesAndLinks) {
  char pool[1024];
  NamespaceConfig config("/vendor/bin/service", pool, sizeof(pool));
  ASSERT_TRUE(read_config(config));
  ASSERT_EQ(config.namespace_count(), size_t(3));
  ASSERT_STREQ(config.namespace_at(0).name, "default");
  ASSERT_STREQ(config.namespace_at(0).search_paths, "/odm/lib:/vendor/lib");
  ASSERT_FALSE(config.namespace_at(0).isolated);
  ASSERT_STREQ(config.namespace_at(1).name, "system");
  ASSERT_TRUE(config.namespace_at(1).isolated);
  ASSERT_TRUE(config.namespace_at(1).visible);
  ASSERT_STREQ(config.namespace_at(1).permitted_paths, "/system");
  ASSERT_EQ(config.link_count(), size_t(2));
  ASSERT_EQ(config.link_at(0).to, size_t(1));
  ASSERT_STREQ(config.link_at(0).shared_libs, "libc.so:libm.so");
  ASSERT_FALSE(config.link_at(0).allow_all);
  ASSERT_TRUE(config.link_at(1).allow_all);
}

TEST(LlvmLibcLdConfigNamespacesTest, ProgramInNoSectionIsRefused) {
  char pool[1024];
  NamespaceConfig config("/elsewhere/program", pool, sizeof(pool));
  ASSERT_FALSE(read_config(config));
}

TEST(LlvmLibcLdConfigNamespacesTest, PoolTooSmallIsRefused) {
  char pool[16];
  NamespaceConfig config("/vendor/bin/service", pool, sizeof(pool));
  ASSERT_FALSE(read_config(config));
}
