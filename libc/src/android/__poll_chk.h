//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __poll_chk.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID___POLL_CHK_H
#define LLVM_LIBC_SRC_ANDROID___POLL_CHK_H

#include "hdr/types/nfds_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_pollfd.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

int __poll_chk(struct pollfd *fds, nfds_t count, int timeout, size_t fds_len);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID___POLL_CHK_H
