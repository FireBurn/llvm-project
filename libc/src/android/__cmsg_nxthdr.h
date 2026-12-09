//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation header for __cmsg_nxthdr.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_ANDROID___CMSG_NXTHDR_H
#define LLVM_LIBC_SRC_ANDROID___CMSG_NXTHDR_H

#include "hdr/types/struct_cmsghdr.h"
#include "hdr/types/struct_msghdr.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

struct cmsghdr *__cmsg_nxthdr(struct msghdr *msg, struct cmsghdr *cmsg);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_ANDROID___CMSG_NXTHDR_H
