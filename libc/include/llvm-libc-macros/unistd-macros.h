#ifndef LLVM_LIBC_MACROS_UNISTD_MACROS_H
#define LLVM_LIBC_MACROS_UNISTD_MACROS_H

#ifdef __linux__
#include "linux/unistd-macros.h"
#endif

#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

// confstr() variables. _CS_PATH is the search path that finds the standard
// utilities, which is what a caller wants when it must not trust PATH.
#if !defined(__ANDROID__) || defined(LIBC_FULL_BUILD)
#define _CS_PATH 0
#endif
// What glibc names its C library and thread library, which some programs ask
// for to report. The values are glibc's.
#if !defined(__ANDROID__) || defined(LIBC_FULL_BUILD)
#define _CS_GNU_LIBC_VERSION 2
#endif
#if !defined(__ANDROID__) || defined(LIBC_FULL_BUILD)
#define _CS_GNU_LIBPTHREAD_VERSION 3
#endif
// The environment a conforming program is run in, named as glibc does.
#if !defined(__ANDROID__) || defined(LIBC_FULL_BUILD)
#define _CS_V6_ENV 1148
#endif
#if !defined(__ANDROID__) || defined(LIBC_FULL_BUILD)
#define _CS_V7_ENV 1149
#endif

#endif // LLVM_LIBC_MACROS_UNISTD_MACROS_H
