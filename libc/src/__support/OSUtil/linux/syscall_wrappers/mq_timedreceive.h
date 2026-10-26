//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Syscall wrapper for mq_timedreceive.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_MQ_TIMEDRECEIVE_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_MQ_TIMEDRECEIVE_H

#include "hdr/types/mqd_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_timespec.h"
#include "src/__support/OSUtil/linux/syscall.h" // syscall_checked
#include "src/__support/common.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h> // For syscall numbers

namespace LIBC_NAMESPACE_DECL {
namespace linux_syscalls {

LIBC_INLINE ErrorOr<ssize_t>
mq_timedreceive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
                unsigned int *msg_prio, const struct timespec *abs_timeout) {
#ifdef SYS_mq_timedreceive_time64
  constexpr long MQ_TIMEDRECEIVE_NUMBER = SYS_mq_timedreceive_time64;
#else
  constexpr long MQ_TIMEDRECEIVE_NUMBER = SYS_mq_timedreceive;
#endif
  LIBC_SANITIZER_SYSCALL_PRE(mq_timedreceive, mqdes, msg_ptr, msg_len, msg_prio,
                             abs_timeout);
  auto syscall_ret = syscall_checked<ssize_t>(
      MQ_TIMEDRECEIVE_NUMBER, mqdes, msg_ptr, msg_len, msg_prio, abs_timeout);
  LIBC_SANITIZER_SYSCALL_POST(mq_timedreceive,
                              syscall_result_to_long(syscall_ret), mqdes,
                              msg_ptr, msg_len, msg_prio, abs_timeout);
  return syscall_ret;
}

} // namespace linux_syscalls
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_SYSCALL_WRAPPERS_MQ_TIMEDRECEIVE_H
