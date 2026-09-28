//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the debugger's list of modules
///
//===----------------------------------------------------------------------===//

#include "hdr/link_macros.h"
#include "src/__support/elf/link_map_chain.h"
#include "src/__support/elf/load_module.h"
#include "src/__support/elf/map_segments.h"
#include "src/link/link_maps.h"
#include "test/UnitTest/Test.h"

using LIBC_NAMESPACE::elf::fill_link_maps;
using LIBC_NAMESPACE::elf::load_module;
using LIBC_NAMESPACE::elf::MappedModule;
using LIBC_NAMESPACE::elf::Module;
using LIBC_NAMESPACE::elf::ModuleSet;
using LIBC_NAMESPACE::elf::unmap_module;
using LIBC_NAMESPACE::link::add_link_map;
using LIBC_NAMESPACE::link::remove_link_map;

static constexpr size_t PAGE = 4096;
static constexpr const char *LIBC_PATH = LIBC_TEST_SHARED_OBJECT;
static constexpr const char *LIBM_PATH = LIBM_TEST_SHARED_OBJECT;

TEST(LlvmLibcLinkMapsTest, StartupChainEndsWithTheLoader) {
  auto libc = load_module(LIBC_PATH, PAGE);
  ASSERT_TRUE(libc.has_value());
  auto libm = load_module(LIBM_PATH, PAGE);
  ASSERT_TRUE(libm.has_value());
  Module modules[2] = {libc.value().module, libm.value().module};

  struct link_map maps[3] = {};
  fill_link_maps(modules, 2, 0, maps);
  EXPECT_TRUE(maps[0].l_prev == nullptr);
  EXPECT_STREQ(maps[0].l_name, "");
  EXPECT_EQ(maps[0].l_addr, modules[0].load_bias());
  EXPECT_TRUE(maps[0].l_ld == modules[0].dynamic().entries());
  EXPECT_TRUE(maps[0].l_next == &maps[1]);
  EXPECT_TRUE(maps[1].l_prev == &maps[0]);
  EXPECT_STREQ(maps[1].l_name, LIBM_PATH);
  EXPECT_TRUE(maps[1].l_next == nullptr);

  // The loader is found from its base address.
  const ElfW(Addr) base = modules[1].load_bias();
  fill_link_maps(modules, 2, base, maps);
  EXPECT_TRUE(maps[1].l_next == &maps[2]);
  EXPECT_EQ(maps[2].l_addr, base);
  EXPECT_TRUE(maps[2].l_ld == modules[1].dynamic().entries());
  EXPECT_TRUE(maps[2].l_next == nullptr);

  unmap_module(libm.value().mapping);
  unmap_module(libc.value().mapping);
}

TEST(LlvmLibcLinkMapsTest, AddingAndRemovingMovesNoOther) {
  auto libc = load_module(LIBC_PATH, PAGE);
  ASSERT_TRUE(libc.has_value());
  auto libm = load_module(LIBM_PATH, PAGE);
  ASSERT_TRUE(libm.has_value());
  auto again = load_module(LIBM_PATH, PAGE);
  ASSERT_TRUE(again.has_value());

  Module modules[3] = {libc.value().module, libm.value().module,
                       again.value().module};
  MappedModule mappings[3] = {libc.value().mapping, libm.value().mapping,
                              again.value().mapping};
  ModuleSet set = {};
  set.modules = modules;
  set.mappings = mappings;
  set.page_size = PAGE;
  set.count = 3;

  struct link_map executable = {};
  struct link_map loader = {};
  executable.l_next = &loader;
  loader.l_prev = &executable;
  struct r_debug debug = {};
  debug.r_map = &executable;

  add_link_map(set, 1, debug);
  struct link_map *first = executable.l_next;
  ASSERT_TRUE(first != &loader);
  EXPECT_STREQ(first->l_name, LIBM_PATH);
  EXPECT_EQ(first->l_addr, modules[1].load_bias());
  EXPECT_TRUE(first->l_prev == &executable);
  EXPECT_TRUE(first->l_next == &loader);

  add_link_map(set, 2, debug);
  EXPECT_TRUE(executable.l_next == first);
  struct link_map *second = first->l_next;
  EXPECT_EQ(second->l_addr, modules[2].load_bias());
  EXPECT_TRUE(second->l_next == &loader);
  EXPECT_TRUE(loader.l_prev == second);

  remove_link_map(set, 2, debug);
  EXPECT_TRUE(first->l_next == &loader);
  EXPECT_TRUE(loader.l_prev == first);

  unmap_module(mappings[2]);
  unmap_module(mappings[1]);
  unmap_module(mappings[0]);
}
