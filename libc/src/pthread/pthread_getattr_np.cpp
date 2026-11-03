//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of the pthread_getattr_np function (GNU extension).
///
//===----------------------------------------------------------------------===//

#include "src/pthread/pthread_getattr_np.h"
#include "hdr/pthread_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_resource_macros.h"
#include "hdr/types/pthread_attr_t.h"
#include "hdr/types/pthread_t.h"
#include "hdr/types/struct_rlimit.h"
#include "src/__support/CPP/atomic.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/prlimit.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/null_check.h"
#include "src/__support/threads/stack_size.h"
#include "src/__support/threads/thread.h"
#include "src/__support/threads/thread_attributes.h"

#include <linux/param.h> // For EXEC_PAGESIZE.

namespace LIBC_NAMESPACE_DECL {

static_assert(sizeof(pthread_t) == sizeof(LIBC_NAMESPACE::Thread),
              "Mismatch between pthread_t and internal Thread.");

LLVM_LIBC_FUNCTION(int, pthread_getattr_np,
                   (pthread_t th, pthread_attr_t *attr)) {
  LIBC_CRASH_ON_NULLPTR(attr);
  auto *thread = reinterpret_cast<Thread *>(&th);

  switch (static_cast<DetachState>(
      thread->attrib->detach_state.load(cpp::MemoryOrder::RELAXED))) {
  case DetachState::DETACHED:
    attr->__detachstate = PTHREAD_CREATE_DETACHED;
    break;
  case DetachState::JOINABLE:
  case DetachState::EXITING:
    // Only JOINABLE threads transit to the exiting state (see thread_exit()).
    attr->__detachstate = PTHREAD_CREATE_JOINABLE;
    break;
  }
  attr->__stack = thread->attrib->stack;
  attr->__stacksize = thread->attrib->stacksize;
  attr->__guardsize = thread->attrib->guardsize;

  // The first thread's stack has no size of its own: it is given a page at a
  // time as it is used, up to whatever the limit on it says. Callers ask for
  // this to know where the stack ends, so the limit is what to report, and
  // the low address follows from it.
  if (attr->__stacksize == PTHREAD_STACK_DYNAMIC_NP) {
    // Without a limit there is no low address to state, and default_stacksize
    // then gives a size that describes the stack rather than all of memory.
    const uintptr_t top = reinterpret_cast<uintptr_t>(thread->attrib->stack);
    size_t room = default_stacksize() & ~size_t(EXEC_PAGESIZE - 1);
    if (room >= top)
      room = top - EXEC_PAGESIZE;
    attr->__stacksize = room;
    attr->__stack = reinterpret_cast<void *>(top - room);
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
