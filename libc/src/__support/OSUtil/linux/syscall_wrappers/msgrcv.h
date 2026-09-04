//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Syscall wrapper for msgrcv.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_MSGRCV_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_MSGRCV_H

#include "hdr/types/size_t.h"
#include "src/__support/OSUtil/linux/syscall.h" // syscall_checked
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

LIBC_INLINE ErrorOr<long> msgrcv(int msqid, void *msgp, size_t msgsz,
                                 long msgtyp, int msgflg) {
  LIBC_SANITIZER_SYSCALL_PRE(msgrcv, msqid, msgp, msgsz, msgtyp, msgflg);
  auto syscall_ret =
      syscall_checked<long>(SYS_msgrcv, msqid, msgp, msgsz, msgtyp, msgflg);
  LIBC_SANITIZER_SYSCALL_POST(msgrcv, syscall_result_to_long(syscall_ret),
                              msqid, msgp, msgsz, msgtyp, msgflg);
  return syscall_ret;
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_MSGRCV_H
