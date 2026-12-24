add_libc_testsuite(libc-elf-tests)

# map_segments_test writes a backing file to map.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/testdata)

add_libc_test(
  dynamic_test
  SUITE
    libc-support-tests
  SRCS
    dynamic_test.cpp
  DEPENDS
    libc.src.__support.elf.dynamic
    libc.src.__support.elf.elf_types
)

add_libc_test(
  hash_test
  SUITE
    libc-support-tests
  SRCS
    hash_test.cpp
  DEPENDS
    libc.src.__support.elf.hash
)

add_libc_test(
  symbol_test
  SUITE
    libc-support-tests
  SRCS
    symbol_test.cpp
  DEPENDS
    libc.src.__support.elf.symbol
)

add_libc_test(
  relocation_test
  SUITE
    libc-support-tests
  SRCS
    relocation_test.cpp
  DEPENDS
    libc.src.__support.elf.elf_types
    libc.src.__support.elf.relocation
)

add_libc_test(
  module_test
  SUITE
    libc-support-tests
  SRCS
    module_test.cpp
  DEPENDS
    libc.src.__support.elf.elf_types
    libc.src.__support.elf.module
)

add_libc_test(
  relr_test
  SUITE
    libc-support-tests
  SRCS
    relr_test.cpp
  DEPENDS
    libc.src.__support.elf.relocation
)

add_libc_test(
  self_relocate_test
  SUITE
    libc-support-tests
  SRCS
    self_relocate_test.cpp
  DEPENDS
    libc.hdr.elf_macros
    libc.hdr.link_macros
    libc.hdr.types.size_t
    libc.src.__support.elf.relocation
    libc.src.__support.elf.self_relocate
)

add_libc_test(
  tls_layout_test
  SUITE
    libc-support-tests
  SRCS
    tls_layout_test.cpp
  DEPENDS
    libc.src.__support.elf.tls_layout
)


add_libc_test(
  load_layout_test
  SUITE
    libc-support-tests
  SRCS
    load_layout_test.cpp
  DEPENDS
    libc.src.__support.elf.elf_types
    libc.src.__support.elf.load_layout
)

add_libc_test(
  map_segments_test
  SUITE
    libc-support-tests
  SRCS
    map_segments_test.cpp
  DEPENDS
    libc.hdr.errno_macros
    libc.hdr.fcntl_macros
    libc.src.__support.OSUtil.linux.syscall_wrappers.close
    libc.src.__support.OSUtil.linux.syscall_wrappers.open
    libc.src.__support.OSUtil.linux.syscall_wrappers.write
    libc.src.__support.c_string
    libc.src.__support.elf.elf_types
    libc.src.__support.elf.map_segments
)

if(LIBC_ENABLE_SHARED)
  add_libc_test(
    load_module_test
    SUITE
      libc-support-tests
    SRCS
      load_module_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_SHARED_OBJECT="$<TARGET_FILE:libc-shared>"
    DEPENDS
      libc.src.__support.elf.load_module
  )
endif()

if(LIBC_ENABLE_SHARED)
  add_library(libc-test-ifunc-object SHARED ifunc_object.cpp)
  target_compile_options(libc-test-ifunc-object PRIVATE
    -fPIC -fno-exceptions -fno-rtti)
  target_link_options(libc-test-ifunc-object PRIVATE -nostdlib)

  add_libc_test(
    bind_test
    SUITE
      libc-support-tests
    SRCS
      bind_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_SHARED_OBJECT="$<TARGET_FILE:libc-shared>"
      -DLIBM_TEST_SHARED_OBJECT="$<TARGET_FILE:libm-shared>"
      -DLIBC_TEST_IFUNC_OBJECT="$<TARGET_FILE:libc-test-ifunc-object>"
    DEPENDS
      libc.src.__support.elf.bind
      libc.src.__support.elf.load_module
  )
  add_dependencies(libc.test.src.__support.elf.bind_test.__build__
    libc-shared libm-shared libc-test-ifunc-object)
endif()

if(LIBC_ENABLE_SHARED)
  add_libc_test(
    tls_block_test
    SUITE
      libc-support-tests
    SRCS
      tls_block_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_SHARED_OBJECT="$<TARGET_FILE:libc-shared>"
    DEPENDS
      libc.src.__support.elf.elf_types
      libc.src.__support.elf.load_module
      libc.src.__support.elf.tls_block
  )
endif()

add_libc_test(
  startup_stack_test
  SUITE
    libc-support-tests
  SRCS
    startup_stack_test.cpp
  DEPENDS
    libc.hdr.sys_auxv_macros
    libc.src.__support.elf.startup_stack
)

add_libc_test(
  run_path_test
  SUITE
    libc-support-tests
  SRCS
    run_path_test.cpp
  DEPENDS
    libc.src.__support.CPP.string_view
    libc.src.__support.elf.run_path
)

add_libc_test(
  search_paths_test
  SUITE
    libc-support-tests
  SRCS
    search_paths_test.cpp
  DEPENDS
    libc.hdr.fcntl_macros
    libc.hdr.sys_stat_macros
    libc.src.__support.CPP.scope
    libc.src.__support.elf.search
    libc.src.fcntl.open
    libc.src.sys.stat.mkdir
    libc.src.unistd.close
    libc.src.unistd.rmdir
    libc.src.unistd.symlink
    libc.src.unistd.unlink
    libc.src.unistd.write
    libc.test.UnitTest.ErrnoCheckingTest
    libc.test.UnitTest.ErrnoSetterMatcher
)

if(LIBC_ENABLE_SHARED)
  add_libc_test(
    dtv_test
    SUITE
      libc-support-tests
    SRCS
      dtv_test.cpp
    DEPENDS
      libc.src.__support.elf.dtv
      libc.src.__support.elf.load_module
      libc.src.__support.elf.passive_abi
    COMPILE_OPTIONS
      -DLIBC_TEST_SHARED_OBJECT="$<TARGET_FILE:libc-shared>"
  )
endif()

add_libc_test(
  ld_config_test
  SUITE
    libc-support-tests
  SRCS
    ld_config_test.cpp
  DEPENDS
    libc.src.__support.elf.ld_config
)

add_libc_test(
  ld_config_namespaces_test
  SUITE
    libc-support-tests
  SRCS
    ld_config_namespaces_test.cpp
  DEPENDS
    libc.src.__support.elf.ld_config_namespaces
)

add_libc_test(
  zip_entry_test
  SUITE
    libc-support-tests
  SRCS
    zip_entry_test.cpp
  DEPENDS
    libc.hdr.fcntl_macros
    libc.src.__support.OSUtil.linux.syscall_wrappers.close
    libc.src.__support.OSUtil.linux.syscall_wrappers.open
    libc.src.__support.OSUtil.linux.syscall_wrappers.write
    libc.src.__support.elf.zip_entry
    libc.src.unistd.unlink
)

add_libc_test(
  relro_test
  SUITE
    libc-support-tests
  SRCS
    relro_test.cpp
  DEPENDS
    libc.hdr.fcntl_macros
    libc.src.__support.OSUtil.linux.syscall_wrappers.close
    libc.src.__support.OSUtil.linux.syscall_wrappers.open
    libc.src.__support.elf.relro
    libc.src.unistd.getpagesize
    libc.src.unistd.unlink
)
