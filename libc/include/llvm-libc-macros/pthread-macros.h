//===-- Definition of pthread macros --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_PTHREAD_MACRO_H
#define LLVM_LIBC_MACROS_PTHREAD_MACRO_H

#define PTHREAD_NULL 0

#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1

// Whether a thread may be cancelled at all.
#define PTHREAD_CANCEL_ENABLE 0
#define PTHREAD_CANCEL_DISABLE 1

// When a thread acts on a cancellation request: at its next cancellation
// point, or as soon as the request arrives.
#define PTHREAD_CANCEL_DEFERRED 0
#define PTHREAD_CANCEL_ASYNCHRONOUS 1

// What joining a cancelled thread gives back.
#define PTHREAD_CANCELED ((void *)-1)

#define PTHREAD_MUTEX_NORMAL 0
#define PTHREAD_MUTEX_RECURSIVE 1
#define PTHREAD_MUTEX_ERRORCHECK 2
#define PTHREAD_MUTEX_DEFAULT PTHREAD_MUTEX_NORMAL

#define PTHREAD_MUTEX_STALLED 0
#define PTHREAD_MUTEX_ROBUST 1

#define PTHREAD_BARRIER_SERIAL_THREAD -1

#define PTHREAD_ONCE_INIT 0

#define PTHREAD_PROCESS_PRIVATE 0
#define PTHREAD_PROCESS_SHARED 1

#define PTHREAD_SCOPE_SYSTEM 0
#define PTHREAD_SCOPE_PROCESS 1

#ifdef __ANDROID__ // bionic's values
#define PTHREAD_INHERIT_SCHED 1
#define PTHREAD_EXPLICIT_SCHED 0
#else
#define PTHREAD_INHERIT_SCHED 0
#define PTHREAD_EXPLICIT_SCHED 1
#endif
// What a mutex does about the priority of whoever holds it. Only the first
// is on offer here; see pthread_mutexattr_setprotocol.
#define PTHREAD_PRIO_NONE 0
#define PTHREAD_PRIO_INHERIT 1
#define PTHREAD_PRIO_PROTECT 2

#define PTHREAD_MUTEX_INITIALIZER                                              \
  {                                                                            \
      /* .__ftxw = */ {0},     /* .__count = */ 0,                             \
      /* .__owner = */ 0,      /* .__nusers = */ 0,                            \
      /* .__kind = */ 0,       /* .__spins = */ 0,                             \
      /* .__reserved = */ {0},                                                 \
  }

// glibc's initializers for the other kinds, which it keeps in the low bits of
// the kind word, as this does.
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP                                 \
  {                                                                            \
      /* .__ftxw = */ {0},     /* .__count = */ 0,                             \
      /* .__owner = */ 0,      /* .__nusers = */ 0,                            \
      /* .__kind = */ 1,       /* .__spins = */ 0,                             \
      /* .__reserved = */ {0},                                                 \
  }

#define PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP                                \
  {                                                                            \
      /* .__ftxw = */ {0},     /* .__count = */ 0,                             \
      /* .__owner = */ 0,      /* .__nusers = */ 0,                            \
      /* .__kind = */ 2,       /* .__spins = */ 0,                             \
      /* .__reserved = */ {0},                                                 \
  }

#define PTHREAD_COND_INITIALIZER                                               \
  {                                                                            \
      /* .__waiter_queue = */ {{NULL, NULL}},                                  \
      /* .__futex = */ {0},                                                    \
      /* .__is_shared = */ 0,                                                  \
      /* .__is_monotonic = */ 0,                                               \
      /* .__padding = */ {0},                                                  \
  }

#define PTHREAD_RWLOCK_INITIALIZER                                             \
  {                                                                            \
      /* .__raw = */ {                                                         \
          /* .__flags = */ 0,                                                  \
          /* .__state = */ 0,                                                  \
          /* .__wait_queue_mutex = */ {0},                                     \
          /* .__pending_readers = */ {0},                                      \
          /* .__pending_writers = */ {0},                                      \
          /* .__reader_serialization = */ {0},                                 \
          /* .__writer_serialization = */ {0},                                 \
      },                                                                       \
      /* .__write_tid = */ 0,                                                  \
  }

#define pthread_cleanup_push(routine, arg)                                     \
  do {                                                                         \
    struct __pthread_cleanup_frame __cleanup_frame;                            \
  __pthread_cleanup_push(&__cleanup_frame, (routine), (arg))

#define pthread_cleanup_pop(execute)                                           \
  __pthread_cleanup_pop((execute));                                            \
  }                                                                            \
  while (0)

// glibc extensions
#ifndef PTHREAD_STACK_MIN
#define PTHREAD_STACK_MIN (1 << 14) // 16KB
#endif                              // PTHREAD_STACK_MIN
#define PTHREAD_RWLOCK_PREFER_READER_NP 0
#define PTHREAD_RWLOCK_PREFER_WRITER_NP 1
#define PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP 2

// llvm libc extensions
#define PTHREAD_STACK_DYNAMIC_NP 0

#endif // LLVM_LIBC_MACROS_PTHREAD_MACRO_H
