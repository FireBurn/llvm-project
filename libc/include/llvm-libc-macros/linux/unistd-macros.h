//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux specific declarations of macros from unistd.h.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_LINUX_UNISTD_MACROS_H
#define LLVM_LIBC_MACROS_LINUX_UNISTD_MACROS_H

#include <linux/close_range.h>

#include "../access-mode-macros.h"

// Whence values for lseek beyond the three the standard defines. These find
// where a sparse file's data and its holes begin.
#define SEEK_DATA 3
#define SEEK_HOLE 4


// Values for command argument to the lockf(...) function.
#define F_ULOCK 0
#define F_LOCK 1
#define F_TLOCK 2
#define F_TEST 3

// The numbers are the ones Linux already uses, so a program built against
// another libc and run here asks the same questions.
#ifdef __ANDROID__
// bionic's numbers, which are compiled into Android binaries. The names it
// does not have are numbered from 1000.
#define _SC_ARG_MAX 0x0000
#define _SC_CHILD_MAX 0x0005
#define _SC_CLK_TCK 0x0006
#define _SC_NGROUPS_MAX 0x000a
#define _SC_OPEN_MAX 0x000b
#define _SC_STREAM_MAX 0x001b
#define _SC_TZNAME_MAX 0x001c
#define _SC_JOB_CONTROL 0x0017
#define _SC_SAVED_IDS 0x0018
#define _SC_VERSION 0x0019
#define _SC_PAGESIZE 0x0027
#define _SC_PAGE_SIZE 0x0028
#define _SC_LINE_MAX 0x0009
#define _SC_RE_DUP_MAX 0x001a
#define _SC_IOV_MAX 0x0026
#define _SC_AIO_LISTIO_MAX 0x002e
#define _SC_AIO_MAX 0x002f
#define _SC_AIO_PRIO_DELTA_MAX 0x0030
#define _SC_MQ_OPEN_MAX 0x0032
#define _SC_RTSIG_MAX 0x0034
#define _SC_SEM_NSEMS_MAX 0x0035
#define _SC_SIGQUEUE_MAX 0x0037
#define _SC_TIMER_MAX 0x0038
#define _SC_BC_BASE_MAX 0x0001
#define _SC_BC_DIM_MAX 0x0002
#define _SC_BC_SCALE_MAX 0x0003
#define _SC_BC_STRING_MAX 0x0004
#define _SC_COLL_WEIGHTS_MAX 0x0007
#define _SC_EXPR_NEST_MAX 0x0008
#define _SC_LEVEL1_ICACHE_SIZE 0x008f
#define _SC_LEVEL1_ICACHE_ASSOC 0x0090
#define _SC_LEVEL1_ICACHE_LINESIZE 0x0091
#define _SC_LEVEL1_DCACHE_SIZE 0x0092
#define _SC_LEVEL1_DCACHE_ASSOC 0x0093
#define _SC_LEVEL1_DCACHE_LINESIZE 0x0094
#define _SC_LEVEL2_CACHE_SIZE 0x0095
#define _SC_LEVEL2_CACHE_ASSOC 0x0096
#define _SC_LEVEL2_CACHE_LINESIZE 0x0097
#define _SC_LEVEL3_CACHE_SIZE 0x0098
#define _SC_LEVEL3_CACHE_ASSOC 0x0099
#define _SC_LEVEL3_CACHE_LINESIZE 0x009a
#define _SC_LEVEL4_CACHE_SIZE 0x009b
#define _SC_LEVEL4_CACHE_ASSOC 0x009c
#define _SC_LEVEL4_CACHE_LINESIZE 0x009d
#define _SC_GETGR_R_SIZE_MAX 0x0047
#define _SC_GETPW_R_SIZE_MAX 0x0048
#define _SC_THREAD_DESTRUCTOR_ITERATIONS 0x004a
#define _SC_LOGIN_NAME_MAX 0x0049
#define _SC_TTY_NAME_MAX 0x004e
#define _SC_THREAD_STACK_MIN 0x004c
#define _SC_THREAD_THREADS_MAX 0x004d
#define _SC_THREAD_KEYS_MAX 0x004b
#define _SC_ATEXIT_MAX 0x0025
#define _SC_SYMLOOP_MAX 0x0079
#define _SC_HOST_NAME_MAX 0x006f
#define _SC_THREADS 0x004f
#define _SC_THREAD_SAFE_FUNCTIONS 0x0055
#define _SC_THREAD_ATTR_STACKADDR 0x0050
#define _SC_THREAD_ATTR_STACKSIZE 0x0051
#define _SC_THREAD_PRIORITY_SCHEDULING 0x0052
#define _SC_THREAD_PRIO_INHERIT 0x0053
#define _SC_THREAD_PRIO_PROTECT 0x0054
#define _SC_THREAD_PROCESS_SHARED 0x007b
#define _SC_NPROCESSORS_CONF 0x0060
#define _SC_NPROCESSORS_ONLN 0x0061
#define _SC_PHYS_PAGES 0x0062
#define _SC_AVPHYS_PAGES 0x0063
#define _SC_THREAD_CPUTIME 0x007a
#define _SC_THREAD_SPORADIC_SERVER 0x007e
#define _SC_THREAD_ROBUST_PRIO_INHERIT 0x007c
#define _SC_THREAD_ROBUST_PRIO_PROTECT 0x007d
#define _SC_TIMERS 0x0046
#define _SC_SYNCHRONIZED_IO 0x0045
#define _SC_FSYNC 0x003a
#define _SC_MAPPED_FILES 0x003b
#define _SC_MEMORY_PROTECTION 0x003e
#define _SC_SEMAPHORES 0x0043
#define _SC_DELAYTIMER_MAX 0x0031
#define _SC_MQ_PRIO_MAX 0x0033
#define _SC_SEM_VALUE_MAX 0x0036
#define _SC_2_VERSION 0x0016
#define _SC_XOPEN_VERSION 0x0020
#define _SC_UIO_MAXIOV _SC_IOV_MAX
#define _SC_XOPEN_UNIX 0x0029
#define _SC_XOPEN_CRYPT 0x001d
#define _SC_XOPEN_ENH_I18N 0x001e
#define _SC_XOPEN_SHM 0x001f
#define _SC_XOPEN_LEGACY 0x0024
#define _SC_XOPEN_REALTIME 0x0022
#define _SC_XOPEN_REALTIME_THREADS 0x0023
#define _SC_XOPEN_STREAMS 0x008d
#define _SC_CLOCK_SELECTION 0x006d
#define _SC_MONOTONIC_CLOCK 0x0064
#define _SC_THREAD_CPUTIME 0x007a
#define _SC_THREAD_SPORADIC_SERVER 0x007e
#define _SC_THREAD_ROBUST_PRIO_INHERIT 0x007c
#define _SC_THREAD_ROBUST_PRIO_PROTECT 0x007d
#define _SC_TIMEOUTS 0x007f
#define _SC_SHELL 0x0074
#define _SC_REALTIME_SIGNALS 0x0042
#define _SC_PRIORITY_SCHEDULING 0x0041
#define _SC_MEMLOCK 0x003c
#define _SC_MEMLOCK_RANGE 0x003d
#define _SC_MESSAGE_PASSING 0x003f
#define _SC_SHARED_MEMORY_OBJECTS 0x0044
#define _SC_ADVISORY_INFO 0x006b
#define _SC_CPUTIME 0x006e
#define _SC_READER_WRITER_LOCKS 0x0072
#define _SC_SPIN_LOCKS 0x0076
#define _SC_REGEXP 0x0073
#define _SC_SPAWN 0x0075
#define _SC_IPV6 0x0070
#define _SC_RAW_SOCKETS 0x0071
#define _SC_ASYNCHRONOUS_IO 0x0039
#define _SC_PRIORITIZED_IO 0x0040
#define _SC_PASS_MAX 0x000c
#define _SC_XOPEN_XCU_VERSION 0x0021
#define _SC_2_C_VERSION 0x000f
#define _SC_XBS5_ILP32_OFF32 0x002a
#define _SC_XBS5_ILP32_OFFBIG 0x002b
#define _SC_XBS5_LP64_OFF64 0x002c
#define _SC_XBS5_LPBIG_OFFBIG 0x002d
#define _SC_2_C_BIND 0x000d
#define _SC_2_C_DEV 0x000e
#define _SC_2_FORT_DEV 0x0011
#define _SC_2_FORT_RUN 0x0012
#define _SC_2_CHAR_TERM 0x0010
#define _SC_2_SW_DEV 0x0014
#define _SC_2_LOCALEDEF 0x0013
#define _SC_2_UPE 0x0015
#define _SC_2_PBS 0x0065
#define _SC_2_PBS_ACCOUNTING 0x0066
#define _SC_2_PBS_LOCATE 0x0068
#define _SC_2_PBS_MESSAGE 0x0069
#define _SC_2_PBS_TRACK 0x006a
#define _SC_2_PBS_CHECKPOINT 0x0067
#define _SC_BARRIERS 0x006c
#define _SC_SPORADIC_SERVER 0x0077
#define _SC_TYPED_MEMORY_OBJECTS 0x0088
#define _SC_TRACE 0x0080
#define _SC_TRACE_EVENT_FILTER 0x0081
#define _SC_TRACE_INHERIT 0x0083
#define _SC_TRACE_LOG 0x0084
#define _SC_V7_ILP32_OFF32 0x0089
#define _SC_V7_ILP32_OFFBIG 0x008a
#define _SC_V7_LP64_OFF64 0x008b
#define _SC_V7_LPBIG_OFFBIG 0x008c
#define _SC_SS_REPL_MAX 0x0078
#define _SC_TRACE_EVENT_NAME_MAX 0x0082
#define _SC_TRACE_NAME_MAX 0x0085
#define _SC_TRACE_SYS_MAX 0x0086
#define _SC_TRACE_USER_EVENT_MAX 0x0087
#else
#define _SC_ARG_MAX 0
#define _SC_CHILD_MAX 1
#define _SC_CLK_TCK 2
#define _SC_NGROUPS_MAX 3
#define _SC_OPEN_MAX 4
#define _SC_STREAM_MAX 5
#define _SC_TZNAME_MAX 6
#define _SC_JOB_CONTROL 7
#define _SC_SAVED_IDS 8
#define _SC_VERSION 29
#define _SC_PAGESIZE 30
#define _SC_PAGE_SIZE _SC_PAGESIZE
#define _SC_LINE_MAX 43
#define _SC_RE_DUP_MAX 44
#define _SC_IOV_MAX 60
#define _SC_AIO_LISTIO_MAX 23
#define _SC_AIO_MAX 24
#define _SC_AIO_PRIO_DELTA_MAX 25
#define _SC_MQ_OPEN_MAX 27
#define _SC_RTSIG_MAX 31
#define _SC_SEM_NSEMS_MAX 32
#define _SC_SIGQUEUE_MAX 34
#define _SC_TIMER_MAX 35
#define _SC_BC_BASE_MAX 36
#define _SC_BC_DIM_MAX 37
#define _SC_BC_SCALE_MAX 38
#define _SC_BC_STRING_MAX 39
#define _SC_COLL_WEIGHTS_MAX 40
#define _SC_EXPR_NEST_MAX 42
#define _SC_LEVEL1_ICACHE_SIZE 185
#define _SC_LEVEL1_ICACHE_ASSOC 186
#define _SC_LEVEL1_ICACHE_LINESIZE 187
#define _SC_LEVEL1_DCACHE_SIZE 188
#define _SC_LEVEL1_DCACHE_ASSOC 189
#define _SC_LEVEL1_DCACHE_LINESIZE 190
#define _SC_LEVEL2_CACHE_SIZE 191
#define _SC_LEVEL2_CACHE_ASSOC 192
#define _SC_LEVEL2_CACHE_LINESIZE 193
#define _SC_LEVEL3_CACHE_SIZE 194
#define _SC_LEVEL3_CACHE_ASSOC 195
#define _SC_LEVEL3_CACHE_LINESIZE 196
#define _SC_LEVEL4_CACHE_SIZE 197
#define _SC_LEVEL4_CACHE_ASSOC 198
#define _SC_LEVEL4_CACHE_LINESIZE 199
#define _SC_GETGR_R_SIZE_MAX 69
#define _SC_GETPW_R_SIZE_MAX 70
#define _SC_THREAD_DESTRUCTOR_ITERATIONS 73
#define _SC_LOGIN_NAME_MAX 71
#define _SC_TTY_NAME_MAX 72
#define _SC_THREAD_STACK_MIN 75
#define _SC_THREAD_THREADS_MAX 76
#define _SC_THREAD_KEYS_MAX 74
#define _SC_ATEXIT_MAX 87
#define _SC_SYMLOOP_MAX 173
#define _SC_HOST_NAME_MAX 180
#define _SC_THREADS 67
#define _SC_THREAD_SAFE_FUNCTIONS 68
#define _SC_THREAD_ATTR_STACKADDR 77
#define _SC_THREAD_ATTR_STACKSIZE 78
#define _SC_THREAD_PRIORITY_SCHEDULING 79
#define _SC_THREAD_PRIO_INHERIT 80
#define _SC_THREAD_PRIO_PROTECT 81
#define _SC_THREAD_PROCESS_SHARED 82
#define _SC_NPROCESSORS_CONF 83
#define _SC_NPROCESSORS_ONLN 84
#define _SC_PHYS_PAGES 85
#define _SC_AVPHYS_PAGES 86
#define _SC_THREAD_CPUTIME 139
#define _SC_THREAD_SPORADIC_SERVER 161
#define _SC_THREAD_ROBUST_PRIO_INHERIT 247
#define _SC_THREAD_ROBUST_PRIO_PROTECT 248
#define _SC_TIMERS 11
#define _SC_SYNCHRONIZED_IO 14
#define _SC_FSYNC 15
#define _SC_MAPPED_FILES 16
#define _SC_MEMORY_PROTECTION 19
#define _SC_SEMAPHORES 21
#define _SC_DELAYTIMER_MAX 26
#define _SC_MQ_PRIO_MAX 28
#define _SC_SEM_VALUE_MAX 33
#define _SC_2_VERSION 46
#define _SC_XOPEN_VERSION 89
#define _SC_UIO_MAXIOV _SC_IOV_MAX
#define _SC_XOPEN_UNIX 91
#define _SC_XOPEN_CRYPT 92
#define _SC_XOPEN_ENH_I18N 93
#define _SC_XOPEN_SHM 94
#define _SC_XOPEN_LEGACY 129
#define _SC_XOPEN_REALTIME 130
#define _SC_XOPEN_REALTIME_THREADS 131
#define _SC_XOPEN_STREAMS 246
#define _SC_CLOCK_SELECTION 137
#define _SC_MONOTONIC_CLOCK 149
#define _SC_THREAD_CPUTIME 139
#define _SC_THREAD_SPORADIC_SERVER 161
#define _SC_THREAD_ROBUST_PRIO_INHERIT 247
#define _SC_THREAD_ROBUST_PRIO_PROTECT 248
#define _SC_TIMEOUTS 164
#define _SC_SHELL 157
#define _SC_REALTIME_SIGNALS 9
#define _SC_PRIORITY_SCHEDULING 10
#define _SC_MEMLOCK 17
#define _SC_MEMLOCK_RANGE 18
#define _SC_MESSAGE_PASSING 20
#define _SC_SHARED_MEMORY_OBJECTS 22
#define _SC_ADVISORY_INFO 132
#define _SC_CPUTIME 138
#define _SC_READER_WRITER_LOCKS 153
#define _SC_SPIN_LOCKS 154
#define _SC_REGEXP 155
#define _SC_SPAWN 159
#define _SC_IPV6 235
#define _SC_RAW_SOCKETS 236
#define _SC_ASYNCHRONOUS_IO 12
#define _SC_PRIORITIZED_IO 13
#define _SC_PASS_MAX 88
#define _SC_XOPEN_XCU_VERSION 90
#define _SC_2_C_VERSION 96
#define _SC_XBS5_ILP32_OFF32 125
#define _SC_XBS5_ILP32_OFFBIG 126
#define _SC_XBS5_LP64_OFF64 127
#define _SC_XBS5_LPBIG_OFFBIG 128
#define _SC_2_C_BIND 47
#define _SC_2_C_DEV 48
#define _SC_2_FORT_DEV 49
#define _SC_2_FORT_RUN 50
#define _SC_2_CHAR_TERM 95
#define _SC_2_SW_DEV 51
#define _SC_2_LOCALEDEF 52
#define _SC_2_UPE 97
#define _SC_2_PBS 168
#define _SC_2_PBS_ACCOUNTING 169
#define _SC_2_PBS_LOCATE 170
#define _SC_2_PBS_MESSAGE 171
#define _SC_2_PBS_TRACK 172
#define _SC_2_PBS_CHECKPOINT 175
#define _SC_BARRIERS 133
#define _SC_SPORADIC_SERVER 160
#define _SC_TYPED_MEMORY_OBJECTS 165
#define _SC_TRACE 181
#define _SC_TRACE_EVENT_FILTER 182
#define _SC_TRACE_INHERIT 183
#define _SC_TRACE_LOG 184
#define _SC_V7_ILP32_OFF32 237
#define _SC_V7_ILP32_OFFBIG 238
#define _SC_V7_LP64_OFF64 239
#define _SC_V7_LPBIG_OFFBIG 240
#define _SC_SS_REPL_MAX 241
#define _SC_TRACE_EVENT_NAME_MAX 242
#define _SC_TRACE_NAME_MAX 243
#define _SC_TRACE_SYS_MAX 244
#define _SC_TRACE_USER_EVENT_MAX 245
#endif // __ANDROID__

// glibc's numbers.
#ifdef __ANDROID__ // bionic's values
#define _PC_LINK_MAX 1
#define _PC_MAX_CANON 2
#define _PC_MAX_INPUT 3
#define _PC_NAME_MAX 4
#define _PC_PATH_MAX 5
#define _PC_PIPE_BUF 6
#define _PC_CHOWN_RESTRICTED 14
#define _PC_NO_TRUNC 15
#define _PC_VDISABLE 16
#define _PC_SYNC_IO 19
#define _PC_ASYNC_IO 17
#define _PC_PRIO_IO 18
#else
#define _PC_LINK_MAX 0
#define _PC_MAX_CANON 1
#define _PC_MAX_INPUT 2
#define _PC_NAME_MAX 3
#define _PC_PATH_MAX 4
#define _PC_PIPE_BUF 5
#define _PC_CHOWN_RESTRICTED 6
#define _PC_NO_TRUNC 7
#define _PC_VDISABLE 8
#define _PC_SYNC_IO 9
#define _PC_ASYNC_IO 10
#define _PC_PRIO_IO 11
#endif
#ifdef __ANDROID__ // not in bionic, kept clear of its numbers
#define _PC_SOCK_MAXBUF 100
#else
#define _PC_SOCK_MAXBUF 12
#endif
#ifdef __ANDROID__ // bionic's values
#define _PC_FILESIZEBITS 0
#define _PC_REC_INCR_XFER_SIZE 9
#define _PC_REC_MAX_XFER_SIZE 10
#define _PC_REC_MIN_XFER_SIZE 11
#define _PC_REC_XFER_ALIGN 12
#define _PC_ALLOC_SIZE_MIN 8
#define _PC_SYMLINK_MAX 13
#define _PC_2_SYMLINKS 7
#else
#define _PC_FILESIZEBITS 13
#define _PC_REC_INCR_XFER_SIZE 14
#define _PC_REC_MAX_XFER_SIZE 15
#define _PC_REC_MIN_XFER_SIZE 16
#define _PC_REC_XFER_ALIGN 17
#define _PC_ALLOC_SIZE_MIN 18
#define _PC_SYMLINK_MAX 19
#define _PC_2_SYMLINKS 20
#endif

// TODO: Move these limit macros to a separate file
// The edition of POSIX these interfaces follow. This is what a program reads
// to find out it is on a POSIX system at all, and without it configure
// scripts fall back to pre-POSIX interfaces which are not here.
#define _POSIX_VERSION 202405L
#define _POSIX2_VERSION 202405L
#define _XOPEN_VERSION 800
#define _XOPEN_UNIX 1
#define _XOPEN_CRYPT -1
#define _XOPEN_ENH_I18N -1
#define _XOPEN_SHM 1
#define _XOPEN_LEGACY -1
#define _XOPEN_REALTIME -1
#define _XOPEN_REALTIME_THREADS -1
#define _XOPEN_STREAMS -1

// The options which are supported. Leaving one undefined means it has to be
// asked about at run time with sysconf; a value of -1 would mean it is not
// available at all.
#define _POSIX_CHOWN_RESTRICTED 1
#define _POSIX_THREADS _POSIX_VERSION
#define _POSIX_THREAD_SAFE_FUNCTIONS _POSIX_VERSION
#define _POSIX_THREAD_ATTR_STACKADDR _POSIX_VERSION
#define _POSIX_THREAD_ATTR_STACKSIZE _POSIX_VERSION
#define _POSIX_THREAD_PROCESS_SHARED _POSIX_VERSION
#define _POSIX_THREAD_PRIORITY_SCHEDULING _POSIX_VERSION
#define _POSIX_THREAD_CPUTIME _POSIX_VERSION
#define _POSIX_THREAD_PRIO_INHERIT _POSIX_VERSION
#define _POSIX_THREAD_PRIO_PROTECT -1
#define _POSIX_THREAD_ROBUST_PRIO_INHERIT -1
#define _POSIX_THREAD_ROBUST_PRIO_PROTECT -1
#define _POSIX_THREAD_SPORADIC_SERVER -1
#define _POSIX_JOB_CONTROL 1
#define _POSIX_SAVED_IDS 1
#define _POSIX_MAPPED_FILES 202405L
#define _POSIX_MEMORY_PROTECTION 202405L
#define _POSIX_FSYNC 202405L
#define _POSIX_SYNCHRONIZED_IO 202405L
#define _POSIX_TIMERS 202405L
#define _POSIX_MONOTONIC_CLOCK 202405L
#define _POSIX_CLOCK_SELECTION 202405L
#define _POSIX_SEMAPHORES 202405L
// sem_timedwait, pthread_mutex_timedlock, the rwlock pair and
// mq_timedsend are all here, which is the whole of this option.
#define _POSIX_TIMEOUTS 202405L
#define _POSIX_REALTIME_SIGNALS 202405L
#define _POSIX_PRIORITY_SCHEDULING 202405L
#define _POSIX_MEMLOCK 202405L
#define _POSIX_MEMLOCK_RANGE 202405L
#define _POSIX_MESSAGE_PASSING 202405L
#define _POSIX_SHARED_MEMORY_OBJECTS 202405L
#define _POSIX_ADVISORY_INFO 202405L
#define _POSIX_CPUTIME 202405L
#define _POSIX_READER_WRITER_LOCKS 202405L
#define _POSIX_SPIN_LOCKS 202405L
#define _POSIX_REGEXP 202405L
#define _POSIX_SPAWN 202405L
#define _POSIX_IPV6 202405L
#define _POSIX_RAW_SOCKETS 202405L
#define _POSIX_BARRIERS 202405L
#define _POSIX2_C_BIND 202405L
#define _POSIX2_C_VERSION 202405L
#define _POSIX2_C_DEV 202405L
#define _POSIX2_CHAR_TERM 202405L
// There is no asynchronous I/O, sporadic server, tracing or typed memory.
#define _POSIX_ASYNCHRONOUS_IO -1
#define _POSIX2_FORT_DEV -1
#define _POSIX2_FORT_RUN -1
#define _POSIX2_SW_DEV -1
#define _POSIX2_LOCALEDEF -1
#define _POSIX2_UPE -1
#define _POSIX2_PBS -1
#define _POSIX2_PBS_ACCOUNTING -1
#define _POSIX2_PBS_LOCATE -1
#define _POSIX2_PBS_MESSAGE -1
#define _POSIX2_PBS_TRACK -1
#define _POSIX2_PBS_CHECKPOINT -1
#define _POSIX_SPORADIC_SERVER -1
#define _POSIX_TRACE -1
#define _POSIX_TRACE_EVENT_FILTER -1
#define _POSIX_TRACE_INHERIT -1
#define _POSIX_TRACE_LOG -1
#define _POSIX_TYPED_MEMORY_OBJECTS -1
#define _POSIX_SHELL 1
#define _POSIX_PIPE_BUF 512
#define _POSIX_NO_TRUNC 1
#define _POSIX_VDISABLE '\0'

#ifndef TEMP_FAILURE_RETRY
#ifdef __ANDROID__
// As bionic: the result has the type of the expression, so that it can
// initialise an int without a narrowing conversion.
#define __TEMP_FAILURE_TYPE(expression) __typeof__(expression)
#else
#define __TEMP_FAILURE_TYPE(expression) long
#endif
#define TEMP_FAILURE_RETRY(expression)                                         \
  (__extension__({                                                             \
    __TEMP_FAILURE_TYPE(expression) __result;                                  \
    do {                                                                       \
      __result = (__TEMP_FAILURE_TYPE(expression))(expression);                \
    } while (__result == -1L && errno == EINTR);                               \
    __result;                                                                  \
  }))
#endif // TEMP_FAILURE_RETRY

#define POSIX_CLOSE_RESTART 0

#endif // LLVM_LIBC_MACROS_LINUX_UNISTD_MACROS_H
