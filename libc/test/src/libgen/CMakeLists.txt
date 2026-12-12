add_libc_testsuite(libc-libgen-tests)

add_libc_test(
  xpg_basename_test
  SUITE
    libc-libgen-tests
  SRCS
    xpg_basename_test.cpp
  DEPENDS
    libc.src.libgen.__xpg_basename
)

add_libc_test(
  dirname_test
  SUITE
    libc-libgen-tests
  SRCS
    dirname_test.cpp
  DEPENDS
    libc.src.libgen.dirname
)

if(LIBC_TEST_SUBPROCESS_TESTS)
  add_libc_test(
    xpg_basename_death_test
    SUITE
      libc-libgen-tests
    SRCS
      xpg_basename_death_test.cpp
    DEPENDS
      libc.src.libgen.__xpg_basename
  )

  # bionic returns a buffer the caller may write to, so there is no death
  # to test.
  if(NOT LIBC_TARGET_TRIPLE MATCHES "android")
    add_libc_test(
      dirname_death_test
      SUITE
        libc-libgen-tests
      SRCS
        dirname_death_test.cpp
      DEPENDS
        libc.src.libgen.dirname
    )
  endif()
endif()
