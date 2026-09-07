//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Linux implementation of getdomainname
///
//===----------------------------------------------------------------------===//

#include "src/unistd/getdomainname.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_utsname.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/uname.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

// There is no syscall for reading the domain name, but uname reports it.
LLVM_LIBC_FUNCTION(int, getdomainname, (char *name, size_t len)) {
  if (name == nullptr) {
    libc_errno = EINVAL;
    return -1;
  }

  struct utsname info;
  ErrorOr<int> ret = linux_syscalls::uname(&info);
  if (!ret) {
    libc_errno = ret.error();
    return -1;
  }

  const size_t written = internal::string_length(info.domainname);
  if (written + 1 > len) {
    libc_errno = EINVAL;
    return -1;
  }
  inline_memcpy(name, info.domainname, written + 1);
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
