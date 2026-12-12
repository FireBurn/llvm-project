//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of bionic's android_unsafe_frame_pointer_chase, the cheap
/// stack trace that memory tools and debuggerd take.
///
//===----------------------------------------------------------------------===//

#include "src/android/android_unsafe_frame_pointer_chase.h"
#include "hdr/signal_macros.h"
#include "hdr/types/stack_t.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sigaltstack.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/thread.h"

namespace LIBC_NAMESPACE_DECL {

// Stores up to `capacity` return addresses and returns how many frames there
// were, which may be more. Code built without frame pointers cuts the trace
// short. Every record followed is higher than the last and inside the stack,
// so a bad one ends the walk rather than faulting or looping.
LLVM_LIBC_FUNCTION(size_t, android_unsafe_frame_pointer_chase,
                   (uintptr_t *buffer, size_t capacity)) {
  struct Record {
    uintptr_t next;
    uintptr_t return_address;
  };

  uintptr_t frame = reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
  uintptr_t top = 0;
  if (const ThreadAttributes *attrib = current_thread().attrib)
    if (attrib->stack != nullptr) {
      const uintptr_t bottom = reinterpret_cast<uintptr_t>(attrib->stack);
      if (frame >= bottom && frame < bottom + attrib->stacksize)
        top = bottom + attrib->stacksize;
    }
  if (top == 0) {
    // On a signal stack, or on one this libc was not told of.
    stack_t alternate{};
    if (linux_syscalls::sigaltstack(nullptr, &alternate) &&
        (alternate.ss_flags & SS_ONSTACK) != 0)
      top = reinterpret_cast<uintptr_t>(alternate.ss_sp) + alternate.ss_size;
  }

  size_t count = 0;
  while (true) {
    const Record *record = reinterpret_cast<const Record *>(frame);
    uintptr_t address = record->return_address;
#if defined(LIBC_TARGET_ARCH_IS_AARCH64)
    // Takes off a pointer authentication code, and does nothing elsewhere.
    register uintptr_t link asm("x30") = address;
    asm("hint #7" : "+r"(link));
    address = link;
#endif
    if (address == 0)
      break;
    if (count < capacity)
      buffer[count] = address;
    ++count;
    // With the end of the stack unknown, only this frame can be trusted.
    if (record->next < frame + sizeof(Record) || top < sizeof(Record) ||
        record->next > top - sizeof(Record) ||
        record->next % sizeof(void *) != 0)
      break;
    frame = record->next;
  }
  return count;
}

} // namespace LIBC_NAMESPACE_DECL
