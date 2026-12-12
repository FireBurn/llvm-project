//===-- Definition of type posix_spawn_file_actions_t ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_POSIX_SPAWN_FILE_ACTIONS_T_H
#define LLVM_LIBC_TYPES_POSIX_SPAWN_FILE_ACTIONS_T_H

#ifdef __ANDROID__
// As above, bionic's is a pointer.
typedef struct __posix_spawn_file_actions {
  void *__front;
  void *__back;
} *posix_spawn_file_actions_t;
#else
typedef struct {
  void *__front;
  void *__back;
  // Unused, and there to give the type glibc's size.
  int __pad[16];
} posix_spawn_file_actions_t;
#endif // __ANDROID__

#endif // LLVM_LIBC_TYPES_POSIX_SPAWN_FILE_ACTIONS_T_H
