//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the interface between the Android libdl and its loader.
///
//===----------------------------------------------------------------------===//

#include "src/android/__loader_android_create_namespace.h"
#include "src/android/__loader_android_get_exported_namespace.h"
#include "src/android/__loader_android_link_namespaces.h"
#include "src/android/__loader_android_link_namespaces_all_libs.h"
#include "src/android/__loader_dlopen.h"
#include "src/dlfcn/dlerror.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::__loader_android_create_namespace;
using LIBC_NAMESPACE::__loader_android_get_exported_namespace;
using LIBC_NAMESPACE::__loader_android_link_namespaces;
using LIBC_NAMESPACE::__loader_android_link_namespaces_all_libs;

static constexpr struct android_namespace_t *NO_NAMESPACE = nullptr;

TEST(LlvmLibcAndroidLoaderTest, FindsTheDefaultNamespace) {
  EXPECT_NE(__loader_android_get_exported_namespace("default"), NO_NAMESPACE);
  EXPECT_EQ(__loader_android_get_exported_namespace("absent"), NO_NAMESPACE);
}

TEST(LlvmLibcAndroidLoaderTest, CreatesAndLinksNamespaces) {
  struct android_namespace_t *from = __loader_android_create_namespace(
      "loader_from", nullptr, nullptr, 0, nullptr, nullptr, nullptr);
  struct android_namespace_t *to = __loader_android_create_namespace(
      "loader_to", nullptr, nullptr, 0, nullptr, from, nullptr);
  ASSERT_NE(from, NO_NAMESPACE);
  ASSERT_NE(to, NO_NAMESPACE);

  EXPECT_TRUE(__loader_android_link_namespaces(from, to, "libone.so"));
  EXPECT_FALSE(__loader_android_link_namespaces(from, to, nullptr));
  EXPECT_NE(LIBC_NAMESPACE::dlerror(), static_cast<char *>(nullptr));
  EXPECT_TRUE(__loader_android_link_namespaces_all_libs(from, to));
  EXPECT_FALSE(__loader_android_link_namespaces_all_libs(from, from));
}

TEST(LlvmLibcAndroidLoaderTest, OpensNothingInAStaticProgram) {
  EXPECT_EQ(LIBC_NAMESPACE::__loader_dlopen("libone.so", 2, nullptr),
            static_cast<void *>(nullptr));
  EXPECT_NE(LIBC_NAMESPACE::dlerror(), static_cast<char *>(nullptr));
}
