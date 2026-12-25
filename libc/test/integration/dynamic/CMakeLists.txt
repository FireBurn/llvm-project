# Programs linked against the shared libc and started by its loader. The
# dlfcn calls refuse to work in a static program, so they can only be tested
# this way.
if(NOT LIBC_ENABLE_SHARED OR NOT TARGET libc-loader)
  return()
endif()

# LLVM links its shared libraries with -z nodelete, which the loader honours,
# and these tests load and unload what they build.
string(REPLACE "-Wl,-z,nodelete" "" CMAKE_SHARED_LINKER_FLAGS
  "${CMAKE_SHARED_LINKER_FLAGS}")

add_library(libc-test-dl-object SHARED dl_object.cpp)
target_compile_options(libc-test-dl-object PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-object PRIVATE -nostdlib
  -Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/dl_object.map)
set_target_properties(libc-test-dl-object PROPERTIES
  LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/dl_object.map)

# Asks dlsym for the next definition from inside a library.
add_library(libc-test-dl-next SHARED dl_next_object.cpp)
target_compile_options(libc-test-dl-next PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
# dlsym comes from the libc the program loads it into.
target_link_options(libc-test-dl-next PRIVATE -nostdlib -Wl,-z,undefs)

# Takes a mutex from a constructor, so it needs the library.
add_library(libc-test-dl-lock-object SHARED dl_lock_object.cpp)
target_include_directories(libc-test-dl-lock-object SYSTEM PRIVATE
  ${LIBC_INCLUDE_DIR})
target_compile_options(libc-test-dl-lock-object PRIVATE
  -fPIC -ffreestanding -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-lock-object PRIVATE -nostdlib
  -Wl,--dynamic-linker=$<TARGET_FILE:libc-loader>)
target_link_libraries(libc-test-dl-lock-object PRIVATE libc-shared)
add_dependencies(libc-test-dl-lock-object libc-headers)

# DT_INIT and DT_FINI come from -init and -fini; nothing else asks for them.
add_library(libc-test-dl-init-object SHARED dl_init_object.cpp)
target_compile_options(libc-test-dl-init-object PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
# The program defines the symbols this records into.
target_link_options(libc-test-dl-init-object PRIVATE -nostdlib
  -Wl,-init=llvm_libc_dl_init -Wl,-fini=llvm_libc_dl_fini
  -Wl,--unresolved-symbols=ignore-all)

add_library(libc-test-dl-open-in-init SHARED dl_open_in_init_object.cpp)
target_include_directories(libc-test-dl-open-in-init SYSTEM PRIVATE
  ${LIBC_INCLUDE_DIR})
target_compile_options(libc-test-dl-open-in-init PRIVATE
  -fPIC -fno-exceptions -fno-rtti
  -DLIBC_TEST_DL_INIT_OBJECT="$<TARGET_FILE:libc-test-dl-init-object>")
target_link_options(libc-test-dl-open-in-init PRIVATE -nostdlib -Wl,-z,undefs)
add_dependencies(libc-test-dl-open-in-init libc-test-dl-init-object)

# Reports from its fini array that it ran.
add_library(libc-test-dl-exit-object SHARED dl_exit_object.cpp)
target_compile_options(libc-test-dl-exit-object PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-exit-object PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)

# Reads the tag mask from its initialiser.
add_library(libc-test-dl-mte SHARED dl_mte_object.cpp)
target_compile_options(libc-test-dl-mte PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-mte PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)

# Registers fork handlers; the program provides what they call.
add_library(libc-test-dl-atfork SHARED dl_atfork_object.cpp)
target_compile_options(libc-test-dl-atfork PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-atfork PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)

# Has a __cfi_check, as code built for cross-library CFI does.
add_library(libc-test-dl-cfi SHARED dl_cfi_object.cpp)
target_compile_options(libc-test-dl-cfi PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-cfi PRIVATE -nostdlib)

# Linked with Android's packed relocation tables.
add_library(libc-test-dl-packed SHARED dl_packed_object.cpp)
target_compile_options(libc-test-dl-packed PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-packed PRIVATE -nostdlib
  -Wl,--pack-dyn-relocs=android+relr -Wl,--use-android-relr-tags
  -Wl,--unresolved-symbols=ignore-all)

# Only a DT_HASH table, which is all some vendor builds carry.
add_library(libc-test-dl-sysv SHARED dl_sysv_object.cpp)
target_compile_options(libc-test-dl-sysv PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-sysv PRIVATE -nostdlib
  -Wl,--hash-style=sysv)

# B needs A. The programs below load A before B, which a walk of the load
# order backwards would initialise the wrong way round.
add_library(libc-test-dl-order-a SHARED dl_order_a.cpp)
target_compile_options(libc-test-dl-order-a PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-order-a PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)
add_library(libc-test-dl-order-b SHARED dl_order_b.cpp)
target_compile_options(libc-test-dl-order-b PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-order-b PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)
target_link_libraries(libc-test-dl-order-b PRIVATE libc-test-dl-order-a)
add_library(libc-test-dl-order-x SHARED dl_order_x.cpp)
target_compile_options(libc-test-dl-order-x PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-order-x PRIVATE -nostdlib)
# Given by file, as for the program below, so that A comes first.
target_link_options(libc-test-dl-order-x PRIVATE
  $<TARGET_FILE:libc-test-dl-order-a> $<TARGET_FILE:libc-test-dl-order-b>
  -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-order-a>)
add_dependencies(libc-test-dl-order-x
  libc-test-dl-order-a libc-test-dl-order-b)

# The same two without a SONAME, so that only the name they were searched for
# tells the loader which is which, and without a path from B to A.
add_library(libc-test-dl-order-unnamed-a SHARED dl_order_a.cpp)
target_compile_options(libc-test-dl-order-unnamed-a PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-order-unnamed-a PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)
add_library(libc-test-dl-order-unnamed-b SHARED dl_order_b.cpp)
target_compile_options(libc-test-dl-order-unnamed-b PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-order-unnamed-b PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all
  # Named as an option, since CMake would give its path, and that would be
  # what B asks for.
  -Wl,--no-as-needed
  -L$<TARGET_FILE_DIR:libc-test-dl-order-unnamed-a>
  -llibc-test-dl-order-unnamed-a)
add_dependencies(libc-test-dl-order-unnamed-b libc-test-dl-order-unnamed-a)
set_target_properties(
  libc-test-dl-order-unnamed-a libc-test-dl-order-unnamed-b PROPERTIES
  NO_SONAME TRUE
  SKIP_BUILD_RPATH TRUE)

# A library without a SONAME and a link to it, which a program that names both
# needs under both names.
add_library(libc-test-dl-twice SHARED dl_twice_object.cpp)
target_compile_options(libc-test-dl-twice PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-twice PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)
set_target_properties(libc-test-dl-twice PROPERTIES NO_SONAME TRUE)
add_custom_command(TARGET libc-test-dl-twice POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E create_symlink
    $<TARGET_FILE_NAME:libc-test-dl-twice>
    $<TARGET_FILE_DIR:libc-test-dl-twice>/liblibc-test-dl-twice-link.so)

# Loaded before main runs, so named even though nothing in it is used.
add_library(libc-test-dl-clearenv SHARED dl_clearenv_object.cpp)
target_include_directories(libc-test-dl-clearenv SYSTEM PRIVATE
  ${LIBC_INCLUDE_DIR})
target_compile_options(libc-test-dl-clearenv PRIVATE
  -fPIC -ffreestanding -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-clearenv PRIVATE -nostdlib -Wl,-z,undefs)
add_dependencies(libc-test-dl-clearenv libc-headers)

# Three libraries, of which the first needs the other two.
foreach(part user provider)
  string(TOUPPER ${part} part_macro)
  add_library(libc-test-dl-scope-${part} SHARED dl_scope_object.cpp)
  target_compile_options(libc-test-dl-scope-${part} PRIVATE
    -fPIC -fno-exceptions -fno-rtti -fsemantic-interposition
    -DLIBC_TEST_SCOPE_${part_macro})
  target_link_options(libc-test-dl-scope-${part} PRIVATE
    -nostdlib -Wl,-z,undefs -Wl,-z,lazy)
endforeach()
add_library(libc-test-dl-scope SHARED dl_scope_object.cpp)
target_compile_options(libc-test-dl-scope PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-scope PRIVATE
  -nostdlib -Wl,-z,undefs -Wl,-z,lazy -Wl,--no-as-needed)
target_link_libraries(libc-test-dl-scope PRIVATE
  libc-test-dl-scope-user libc-test-dl-scope-provider)

foreach(part IN ITEMS object huge user)
  string(TOUPPER ${part} part_macro)
  set(static_tls_source dl_static_tls_object.cpp)
  if(part STREQUAL "user")
    set(static_tls_source dl_static_tls_user.cpp)
  endif()
  add_library(libc-test-dl-static-tls-${part} SHARED ${static_tls_source})
  target_compile_options(libc-test-dl-static-tls-${part} PRIVATE
    -fPIC -fno-exceptions -fno-rtti -DLIBC_TEST_${part_macro})
  target_link_options(libc-test-dl-static-tls-${part} PRIVATE
    -nostdlib -Wl,-z,undefs)
endforeach()
target_link_libraries(libc-test-dl-static-tls-user PRIVATE
  libc-test-dl-static-tls-object)

add_library(libc-test-dl-reopen SHARED dl_reopen_object.cpp)
target_compile_options(libc-test-dl-reopen PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-reopen PRIVATE -nostdlib -Wl,-z,undefs)

add_library(libc-test-dl-reopen-copy SHARED dl_reopen_object.cpp)
target_compile_options(libc-test-dl-reopen-copy PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-reopen-copy PRIVATE -nostdlib -Wl,-z,undefs)

add_library(libc-test-dl-reopen-user SHARED dl_reopen_user.cpp)
target_compile_options(libc-test-dl-reopen-user PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-reopen-user PRIVATE -nostdlib)
target_link_libraries(libc-test-dl-reopen-user PRIVATE libc-test-dl-reopen)

# The last two are in a directory which only the first one's DT_RPATH names, and
# whose path is longer than 256 characters.
string(REPEAT "long" 40 long_name)
set(rpath_dir ${CMAKE_CURRENT_BINARY_DIR}/${long_name}/${long_name})
foreach(part IN ITEMS leaf middle outer)
  string(TOUPPER ${part} part_macro)
  add_library(libc-test-dl-rpath-${part} SHARED dl_rpath_object.cpp)
  target_compile_options(libc-test-dl-rpath-${part} PRIVATE
    -fPIC -fno-exceptions -fno-rtti -DLIBC_TEST_RPATH_${part_macro})
  target_link_options(libc-test-dl-rpath-${part} PRIVATE
    -nostdlib -Wl,-z,undefs)
  set_target_properties(libc-test-dl-rpath-${part} PROPERTIES
    SKIP_BUILD_RPATH TRUE)
  if(NOT part STREQUAL "outer")
    set_target_properties(libc-test-dl-rpath-${part} PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY ${rpath_dir})
  endif()
endforeach()
target_link_libraries(libc-test-dl-rpath-middle PRIVATE libc-test-dl-rpath-leaf)
target_link_libraries(libc-test-dl-rpath-outer PRIVATE
  libc-test-dl-rpath-middle)
target_link_options(libc-test-dl-rpath-outer PRIVATE
  -Wl,--disable-new-dtags -Wl,-rpath,${rpath_dir})

add_library(libc-test-dl-weak-tls SHARED dl_weak_tls_object.cpp)
target_compile_options(libc-test-dl-weak-tls PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-weak-tls PRIVATE -nostdlib -Wl,-z,undefs)

# Reaches its thread local through a TLS descriptor, which only x86_64 and
# aarch64 have support for here.
set(tlsdesc_flags "")
if(LIBC_TARGET_ARCHITECTURE_IS_X86_64)
  set(tlsdesc_flags -mtls-dialect=gnu2)
elseif(LIBC_TARGET_ARCHITECTURE_IS_AARCH64)
  # The driver does not take -mtls-dialect for this target, so the option
  # that the dialect sets underneath is given directly.
  set(tlsdesc_flags "SHELL:-Xclang -enable-tlsdesc")
endif()
if(tlsdesc_flags)
  add_library(libc-test-dl-tlsdesc-object SHARED dl_tlsdesc_object.cpp)
  target_compile_options(libc-test-dl-tlsdesc-object PRIVATE
    -fPIC -fno-exceptions -fno-rtti ${tlsdesc_flags})
  target_link_options(libc-test-dl-tlsdesc-object PRIVATE -nostdlib)
  add_library(libc-test-dl-weak-tlsdesc SHARED dl_weak_tls_object.cpp)
  target_compile_options(libc-test-dl-weak-tlsdesc PRIVATE
    -fPIC -fno-exceptions -fno-rtti ${tlsdesc_flags})
  target_link_options(libc-test-dl-weak-tlsdesc PRIVATE
    -nostdlib -Wl,-z,undefs)
endif()

# An object that needs a library which is built where nothing looks for it.
add_library(libc-test-dl-absent SHARED dl_absent.cpp)
target_compile_options(libc-test-dl-absent PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-absent PRIVATE -nostdlib)
set_target_properties(libc-test-dl-absent PROPERTIES
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/absent)
add_library(libc-test-dl-missing-object SHARED dl_missing_object.cpp)
target_compile_options(libc-test-dl-missing-object PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-missing-object PRIVATE -nostdlib)
target_link_libraries(libc-test-dl-missing-object PRIVATE libc-test-dl-absent)
# No search path to the library it needs, as with one built elsewhere.
set_target_properties(libc-test-dl-missing-object PROPERTIES
  SKIP_BUILD_RPATH TRUE)

add_library(libc-test-dl-user SHARED dl_user.cpp)
target_compile_options(libc-test-dl-user PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-user PRIVATE -nostdlib -Wl,-z,undefs)

# Calls into the program through the PLT, bound when each call is first made.
# The image's compiler links with -z now, which leaves nothing to defer.
add_library(libc-test-dl-lazy-object SHARED dl_lazy_object.cpp)
target_compile_options(libc-test-dl-lazy-object PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-lazy-object PRIVATE -nostdlib
  -Wl,-z,lazy -Wl,-z,undefs)

# Two copies of one library under one name, in two directories, and a library
# that needs it by name. Nothing gives the user a path to either.
foreach(copy 1 2)
  add_library(libc-test-dl-ns-${copy} SHARED dl_ns_object.cpp)
  target_compile_options(libc-test-dl-ns-${copy} PRIVATE
    -fPIC -fno-exceptions -fno-rtti -DLLVM_LIBC_TEST_NS_WHICH=${copy})
  target_link_options(libc-test-dl-ns-${copy} PRIVATE -nostdlib)
  set_target_properties(libc-test-dl-ns-${copy} PROPERTIES
    OUTPUT_NAME nstest
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/ns${copy})
endforeach()
add_library(libc-test-dl-ns-user SHARED dl_ns_user.cpp)
target_compile_options(libc-test-dl-ns-user PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-ns-user PRIVATE -nostdlib)
target_link_libraries(libc-test-dl-ns-user PRIVATE libc-test-dl-ns-1)
set_target_properties(libc-test-dl-ns-user PROPERTIES
  OUTPUT_NAME nsuser
  SKIP_BUILD_RPATH TRUE
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/nsuser)

# Builds one such program from a single source and adds it to the integration
# tests.
function(add_libc_dynamic_test name)
  cmake_parse_arguments(ARG "NO_PIE" ""
    "SRCS;COMPILE_OPTIONS;LINK_OPTIONS;DEPENDS;LINK_LIBRARIES" ${ARGN})
  add_executable(${name} ${ARG_SRCS})
  target_include_directories(${name} SYSTEM PRIVATE ${LIBC_INCLUDE_DIR})
  # A program that is not position independent refers to data in a shared
  # object by an absolute address, which the linker satisfies with a copy
  # relocation.
  set(pie_compile -fPIE)
  set(pie_link -pie)
  if(ARG_NO_PIE)
    set(pie_compile -fno-pic)
    set(pie_link -no-pie)
  endif()
  target_compile_options(${name} PRIVATE
    ${pie_compile} -ffreestanding -fno-exceptions -fno-rtti
    ${ARG_COMPILE_OPTIONS})
  target_link_options(${name} PRIVATE
    -nostdlib ${pie_link} ${ARG_LINK_OPTIONS}
    -Wl,--dynamic-linker=$<TARGET_FILE:libc-loader>
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-shared>)
  target_link_libraries(${name} PRIVATE
    $<TARGET_OBJECTS:libc.startup.${LIBC_TARGET_OS}.crt1>
    libc-shared ${ARG_LINK_LIBRARIES})
  if(LIBC_COMPILER_RT_BUILTINS)
    target_link_libraries(${name} PRIVATE ${LIBC_COMPILER_RT_BUILTINS})
  endif()
  add_dependencies(${name} libc-headers libc-loader libc-startup
    ${ARG_DEPENDS})
  add_custom_target(libc.test.integration.dynamic.${name}
    COMMAND $<TARGET_FILE:${name}>
    DEPENDS ${name}
    COMMENT "Running ${name}")
  add_dependencies(libc-integration-tests
    libc.test.integration.dynamic.${name})
endfunction()

add_libc_dynamic_test(
  dlopen_test
  SRCS
    dlopen_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  DEPENDS
    libc-test-dl-object
)

add_libc_dynamic_test(
  dl_iterate_phdr_test
  SRCS
    dl_iterate_phdr_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  DEPENDS
    libc-test-dl-object
)

add_libc_dynamic_test(
  dlopen_local_test
  SRCS
    dlopen_local_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
    -DLIBC_TEST_DL_USER="$<TARGET_FILE:libc-test-dl-user>"
  DEPENDS
    libc-test-dl-object
    libc-test-dl-user
)

add_libc_dynamic_test(
  dladdr_test
  SRCS
    dladdr_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  DEPENDS
    libc-test-dl-object
)

add_libc_dynamic_test(
  dlsym_test
  SRCS
    dlsym_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
    -DLIBC_TEST_DL_NEXT="$<TARGET_FILE:libc-test-dl-next>"
  DEPENDS
    libc-test-dl-object
    libc-test-dl-next
)

add_libc_dynamic_test(
  copy_reloc_test
  NO_PIE
  SRCS
    copy_reloc_test.cpp
  LINK_LIBRARIES
    libc-test-dl-object
  DEPENDS
    libc-test-dl-object
)

add_libc_dynamic_test(
  init_fini_test
  SRCS
    init_fini_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_INIT_OBJECT="$<TARGET_FILE:libc-test-dl-init-object>"
  LINK_OPTIONS
    -Wl,--export-dynamic
    -Wl,-init=llvm_libc_host_init
  DEPENDS
    libc-test-dl-init-object
)

add_libc_dynamic_test(
  open_in_init_test
  SRCS
    open_in_init_test.cpp
  LINK_OPTIONS
    -Wl,--export-dynamic
  LINK_LIBRARIES
    libc-test-dl-open-in-init
  DEPENDS
    libc-test-dl-init-object
    libc-test-dl-open-in-init
)

add_libc_dynamic_test(
  exit_fini_test
  SRCS
    exit_fini_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_EXIT_OBJECT="$<TARGET_FILE:libc-test-dl-exit-object>"
  LINK_OPTIONS
    -Wl,--export-dynamic
  DEPENDS
    libc-test-dl-exit-object
)

add_library(libc-test-dl-exit-linked SHARED dl_exit_object.cpp)
target_compile_options(libc-test-dl-exit-linked PRIVATE
  -fPIC -fno-exceptions -fno-rtti)
target_link_options(libc-test-dl-exit-linked PRIVATE -nostdlib
  -Wl,--unresolved-symbols=ignore-all)

add_libc_dynamic_test(
  exit_fini_linked_test
  SRCS
    exit_fini_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_LINKED
  LINK_OPTIONS
    -Wl,--export-dynamic
  LINK_LIBRARIES
    libc-test-dl-exit-linked
  DEPENDS
    libc-test-dl-exit-linked
)

add_libc_dynamic_test(
  init_order_test
  SRCS
    init_order_test.cpp
  LINK_OPTIONS
    -Wl,--export-dynamic
    # Given by file, since CMake puts a library after the ones that need it
    # when they are named as libraries, and this wants A first.
    $<TARGET_FILE:libc-test-dl-order-a>
    $<TARGET_FILE:libc-test-dl-order-b>
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-order-a>
  DEPENDS
    libc-test-dl-order-a
    libc-test-dl-order-b
)

add_libc_dynamic_test(
  init_order_unnamed_test
  SRCS
    init_order_test.cpp
  LINK_OPTIONS
    -Wl,--export-dynamic
    -Wl,--no-as-needed
    -L$<TARGET_FILE_DIR:libc-test-dl-order-unnamed-a>
    -llibc-test-dl-order-unnamed-b
    -llibc-test-dl-order-unnamed-a
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-order-unnamed-a>
  DEPENDS
    libc-test-dl-order-unnamed-a
    libc-test-dl-order-unnamed-b
)

add_libc_dynamic_test(
  two_names_test
  SRCS
    two_names_test.cpp
  LINK_OPTIONS
    -Wl,--export-dynamic
    -Wl,--no-as-needed
    -L$<TARGET_FILE_DIR:libc-test-dl-twice>
    -llibc-test-dl-twice
    -llibc-test-dl-twice-link
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-twice>
  DEPENDS
    libc-test-dl-twice
)

add_libc_dynamic_test(
  weak_tls_test
  SRCS
    weak_tls_test.cpp
  LINK_LIBRARIES
    libc-test-dl-weak-tls
  DEPENDS
    libc-test-dl-weak-tls
)

add_libc_dynamic_test(
  init_mte_test
  SRCS
    init_mte_test.cpp
  LINK_OPTIONS
    -Wl,--export-dynamic
    $<TARGET_FILE:libc-test-dl-mte>
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-mte>
  DEPENDS
    libc-test-dl-mte
)

if("libc.src.android.__sF" IN_LIST TARGET_LLVMLIBC_ENTRYPOINTS)
  add_libc_dynamic_test(
    bionic_sf_test
    SRCS
      bionic_sf_test.cpp
  )
endif()

if("libc.src.android.android_dlopen_ext" IN_LIST TARGET_LLVMLIBC_ENTRYPOINTS)
  add_libc_dynamic_test(
    android_dlopen_ext_test
    SRCS
      android_dlopen_ext_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
    DEPENDS
      libc-test-dl-object
  )
endif()

if(LIBC_CONF_BIONIC_TLS_SLOTS)
  add_libc_dynamic_test(
    bionic_tls_slots_test
    SRCS
      bionic_tls_slots_test.cpp
  )
endif()

add_libc_dynamic_test(
  atfork_dlclose_test
  SRCS
    atfork_dlclose_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_ATFORK_OBJECT="$<TARGET_FILE:libc-test-dl-atfork>"
  LINK_OPTIONS
    -Wl,--export-dynamic
  DEPENDS
    libc-test-dl-atfork
)

# Only where the library provides the function, which is on aarch64.
if("libc.src.android.__cfi_slowpath" IN_LIST TARGET_LLVMLIBC_ENTRYPOINTS)
  add_libc_dynamic_test(
    cfi_slowpath_test
    SRCS
      cfi_slowpath_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_DL_CFI_OBJECT="$<TARGET_FILE:libc-test-dl-cfi>"
    DEPENDS
      libc-test-dl-cfi
  )
endif()

add_libc_dynamic_test(
  packed_relocs_test
  SRCS
    packed_relocs_test.cpp
  LINK_OPTIONS
    -Wl,--export-dynamic
    $<TARGET_FILE:libc-test-dl-packed>
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-packed>
  DEPENDS
    libc-test-dl-packed
)

add_libc_dynamic_test(
  sysv_hash_test
  SRCS
    sysv_hash_test.cpp
  LINK_OPTIONS
    $<TARGET_FILE:libc-test-dl-sysv>
    -Wl,-rpath,$<TARGET_FILE_DIR:libc-test-dl-sysv>
  DEPENDS
    libc-test-dl-sysv
)

add_libc_dynamic_test(
  init_order_dlopen_test
  SRCS
    init_order_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DLOPEN
    -DLIBC_TEST_DL_ORDER_OBJECT="$<TARGET_FILE:libc-test-dl-order-x>"
  LINK_OPTIONS
    -Wl,--export-dynamic
  DEPENDS
    libc-test-dl-order-x
)

if(tlsdesc_flags)
  add_libc_dynamic_test(
    tlsdesc_test
    SRCS
      tlsdesc_test.cpp
    LINK_LIBRARIES
      libc-test-dl-tlsdesc-object
    DEPENDS
      libc-test-dl-tlsdesc-object
  )

  add_libc_dynamic_test(
    weak_tlsdesc_test
    SRCS
      weak_tls_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_DESCRIPTOR
    LINK_LIBRARIES
      libc-test-dl-weak-tlsdesc
    DEPENDS
      libc-test-dl-weak-tlsdesc
  )

  add_libc_dynamic_test(
    tlsdesc_dlopen_test
    SRCS
      tlsdesc_test.cpp
    COMPILE_OPTIONS
      -DLIBC_TEST_DLOPEN
      -DLIBC_TEST_DL_TLSDESC_OBJECT="$<TARGET_FILE:libc-test-dl-tlsdesc-object>"
    DEPENDS
      libc-test-dl-tlsdesc-object
  )
endif()

add_libc_dynamic_test(
  preload_missing_test
  SRCS
    preload_missing_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_MISSING_OBJECT="$<TARGET_FILE:libc-test-dl-missing-object>"
  DEPENDS
    libc-test-dl-missing-object
)

add_libc_dynamic_test(
  dlopen_error_test
  SRCS
    dlopen_error_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_MISSING_OBJECT="$<TARGET_FILE:libc-test-dl-missing-object>"
    -DLIBC_TEST_DL_ABSENT_NAME="$<TARGET_FILE_NAME:libc-test-dl-absent>"
    -DLIBC_TEST_DL_USER="$<TARGET_FILE:libc-test-dl-user>"
  DEPENDS
    libc-test-dl-missing-object
    libc-test-dl-user
)

add_libc_dynamic_test(
  environ_alias_test
  SRCS
    environ_alias_test.cpp
)

add_libc_dynamic_test(
  init_environ_test
  SRCS
    init_environ_test.cpp
  LINK_OPTIONS
    -Wl,--no-as-needed
  LINK_LIBRARIES
    libc-test-dl-clearenv
  DEPENDS
    libc-test-dl-clearenv
)

add_libc_dynamic_test(
  dlopen_scope_test
  SRCS
    dlopen_scope_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_SCOPE="$<TARGET_FILE:libc-test-dl-scope>"
    -DLIBC_TEST_DL_MODE=RTLD_NOW
  DEPENDS
    libc-test-dl-scope
)

add_libc_dynamic_test(
  dlopen_scope_lazy_test
  SRCS
    dlopen_scope_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_SCOPE="$<TARGET_FILE:libc-test-dl-scope>"
    -DLIBC_TEST_DL_MODE=RTLD_LAZY
  DEPENDS
    libc-test-dl-scope
)

add_libc_dynamic_test(
  dlopen_static_tls_test
  SRCS
    dlopen_static_tls_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_STATIC_TLS="$<TARGET_FILE:libc-test-dl-static-tls-object>"
    -DLIBC_TEST_DL_STATIC_TLS_HUGE="$<TARGET_FILE:libc-test-dl-static-tls-huge>"
    -DLIBC_TEST_DL_STATIC_TLS_USER="$<TARGET_FILE:libc-test-dl-static-tls-user>"
  DEPENDS
    libc-test-dl-static-tls-object
    libc-test-dl-static-tls-huge
    libc-test-dl-static-tls-user
)

add_libc_dynamic_test(
  dlclose_reopen_test
  SRCS
    dlclose_reopen_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_REOPEN="$<TARGET_FILE:libc-test-dl-reopen>"
    -DLIBC_TEST_DL_REOPEN_COPY="$<TARGET_FILE:libc-test-dl-reopen-copy>"
    -DLIBC_TEST_DL_REOPEN_USER="$<TARGET_FILE:libc-test-dl-reopen-user>"
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  LINK_OPTIONS
    -Wl,--export-dynamic
  DEPENDS
    libc-test-dl-reopen
    libc-test-dl-reopen-copy
    libc-test-dl-reopen-user
    libc-test-dl-object
)

add_libc_dynamic_test(
  inherited_rpath_test
  SRCS
    inherited_rpath_test.cpp
  LINK_LIBRARIES
    libc-test-dl-rpath-outer
  DEPENDS
    libc-test-dl-rpath-outer
)

add_libc_dynamic_test(
  inherited_rpath_dlopen_test
  SRCS
    inherited_rpath_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_RPATH="$<TARGET_FILE:libc-test-dl-rpath-outer>"
  DEPENDS
    libc-test-dl-rpath-outer
)

add_libc_dynamic_test(
  tz_alias_test
  SRCS
    tz_alias_test.cpp
)

add_libc_dynamic_test(
  loader_command_child
  SRCS
    loader_command_child.cpp
)

add_libc_dynamic_test(
  loader_command_test
  SRCS
    loader_command_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_LOADER="$<TARGET_FILE:libc-loader>"
    -DLIBC_TEST_LOADER_CHILD="$<TARGET_FILE:loader_command_child>"
  DEPENDS
    loader_command_child
)

add_libc_dynamic_test(
  lazy_bind_test
  SRCS
    lazy_bind_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_LAZY_OBJECT="$<TARGET_FILE:libc-test-dl-lazy-object>"
  LINK_OPTIONS
    -Wl,--export-dynamic
  DEPENDS
    libc-test-dl-lazy-object
)

add_libc_dynamic_test(
  loader_start_test
  SRCS
    loader_start_test.cpp
)

add_libc_dynamic_test(
  rtld_fini_test
  SRCS
    rtld_fini_test.cpp
  LINK_OPTIONS
    -Wl,-e,test_entry
)

add_libc_dynamic_test(
  lock_in_init_test
  SRCS
    lock_in_init_test.cpp
  LINK_LIBRARIES
    libc-test-dl-lock-object
  DEPENDS
    libc-test-dl-lock-object
)

add_libc_dynamic_test(
  dlinfo_test
  SRCS
    dlinfo_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_NEXT="$<TARGET_FILE:libc-test-dl-next>"
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  DEPENDS
    libc-test-dl-next
    libc-test-dl-object
)

add_libc_dynamic_test(
  dlvsym_test
  SRCS
    dlvsym_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  DEPENDS
    libc-test-dl-object
)

add_libc_dynamic_test(
  dladdr1_test
  SRCS
    dladdr1_test.cpp
  COMPILE_OPTIONS
    -DLIBC_TEST_DL_OBJECT="$<TARGET_FILE:libc-test-dl-object>"
  DEPENDS
    libc-test-dl-object
)

# Started from rcrt1.o instead of an interpreter, and linked with the static
# library, whose objects are position independent in a shared build.
add_executable(static_pie_test static_pie_test.cpp)
target_compile_options(static_pie_test PRIVATE
  -fPIE -ffreestanding -fno-exceptions -fno-rtti)
# The driver may name a dynamic linker of its own, which a static PIE has none of.
target_link_options(static_pie_test PRIVATE -nostdlib -static-pie
  -Wl,--no-dynamic-linker)
target_link_libraries(static_pie_test PRIVATE
  $<TARGET_OBJECTS:libc.startup.${LIBC_TARGET_OS}.rcrt1> libc)
add_dependencies(static_pie_test libc.startup.${LIBC_TARGET_OS}.rcrt1 libc)
if(LIBC_COMPILER_RT_BUILTINS)
  target_link_libraries(static_pie_test PRIVATE ${LIBC_COMPILER_RT_BUILTINS})
endif()
add_custom_target(libc.test.integration.dynamic.static_pie_test
  COMMAND static_pie_test
  DEPENDS static_pie_test)
add_dependencies(libc-integration-tests
  libc.test.integration.dynamic.static_pie_test)

add_libc_dynamic_test(
  dl_namespace_test
  SRCS
    dl_namespace_test.cpp
  COMPILE_OPTIONS
    -DLLVM_LIBC_TEST_NS_ONE="$<TARGET_FILE_DIR:libc-test-dl-ns-1>"
    -DLLVM_LIBC_TEST_NS_TWO="$<TARGET_FILE_DIR:libc-test-dl-ns-2>"
    -DLLVM_LIBC_TEST_NS_USER="$<TARGET_FILE_DIR:libc-test-dl-ns-user>"
    -DLLVM_LIBC_TEST_LIBC_SONAME="$<TARGET_SONAME_FILE_NAME:libc-shared>"
  DEPENDS
    libc-test-dl-ns-1
    libc-test-dl-ns-2
    libc-test-dl-ns-user
)
# It takes the namespace type values from the library's own header.
target_include_directories(dl_namespace_test PRIVATE ${LIBC_SOURCE_DIR})
