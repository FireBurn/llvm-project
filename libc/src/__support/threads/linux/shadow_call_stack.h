//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The shadow call stack of a thread. Code built with
/// -fsanitize=shadow-call-stack keeps its return addresses on it, reached
/// through x18, and on Android the C library provides it for every thread.
/// Elsewhere there is nothing to do.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_THREADS_LINUX_SHADOW_CALL_STACK_H
#define LLVM_LIBC_SRC___SUPPORT_THREADS_LINUX_SHADOW_CALL_STACK_H

#include "hdr/stdint_proxy.h"
#include "hdr/sys_mman_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mprotect.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/munmap.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/architectures.h"

namespace LIBC_NAMESPACE_DECL {
namespace scs {

// Return addresses only, so a small stack will do. It is placed somewhere in a
// much larger reservation, whose remainder faults on overflow and keeps the
// stack's address from being guessed. The sizes are bionic's.
constexpr size_t SIZE = 16 * 1024;
constexpr size_t REGION_SIZE = 16 * 1024 * 1024;

// Gives the calling thread a shadow call stack. Returns the reservation, to
// be passed to release, or null when nothing was mapped. Unless `fresh`, a
// thread that already has one keeps it; a new thread has to ask for `fresh`,
// as it starts with the register of the thread that created it.
LIBC_INLINE void *install([[maybe_unused]] bool fresh = false) {
#if defined(__ANDROID__) && defined(LIBC_TARGET_ARCH_IS_AARCH64)
  uintptr_t current;
  LIBC_INLINE_ASM("mov %0, x18" : "=r"(current));
  if (current != 0 && !fresh)
    return nullptr;
  auto region = linux_syscalls::mmap(nullptr, REGION_SIZE, PROT_NONE,
                                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (!region.has_value())
    return nullptr;
  uintptr_t counter;
  LIBC_INLINE_ASM("mrs %0, cntvct_el0" : "=r"(counter));
  const uintptr_t base = reinterpret_cast<uintptr_t>(region.value());
  const uintptr_t first = (base + SIZE - 1) & ~(SIZE - 1);
  // The last slots are left, so that a guard always follows the stack.
  const uintptr_t slot = first + (counter * 0x9e3779b97f4a7c15 >> 32) %
                                     (REGION_SIZE / SIZE - 2) * SIZE;
  if (!linux_syscalls::mprotect(reinterpret_cast<void *>(slot), SIZE,
                                PROT_READ | PROT_WRITE)
           .has_value()) {
    linux_syscalls::munmap(region.value(), REGION_SIZE);
    return nullptr;
  }
  LIBC_INLINE_ASM("mov x18, %0" ::"r"(slot));
  return region.value();
#else
  return nullptr;
#endif
}

// Only once nothing built to use it will run on the thread again.
LIBC_INLINE void release(void *region) {
  if (region != nullptr)
    linux_syscalls::munmap(region, REGION_SIZE);
}

} // namespace scs
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_THREADS_LINUX_SHADOW_CALL_STACK_H
