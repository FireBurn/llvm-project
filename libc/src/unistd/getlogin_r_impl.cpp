//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getlogin_r that other functions share
///
//===----------------------------------------------------------------------===//

#include "src/unistd/getlogin_r_impl.h"

#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_passwd.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getuid.h"
#include "src/__support/common.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/pwd/pwd_utils.h"
#include "src/stdlib/environ_internal.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

static int copy_out(const char *name, char *buf, size_t bufsize) {
  size_t len = internal::string_length(name);
  if (len + 1 > bufsize)
    return ERANGE;
  for (size_t i = 0; i <= len; ++i)
    buf[i] = name[i];
  return 0;
}

// There is no utmp here to ask which name was logged in with, so the answer
// comes from LOGNAME, which the login activity is what sets, and failing
// that from the password database entry of the user the process is running
// as.
namespace internal {

int getlogin_r_impl(char *buf, size_t bufsize) {
  if (buf == nullptr || bufsize == 0)
    return EINVAL;

  if (const char *name =
          internal::EnvironmentManager::get_instance().get("LOGNAME");
      name != nullptr && name[0] != '\0')
    return copy_out(name, buf, bufsize);

  struct passwd entry;
  ScopedDynamicBuffer storage;
  ErrorOr<bool> found = Error(ERANGE);
  while (!found.has_value() && found.error() == ERANGE) {
    if (!storage.grow())
      return ENOMEM;
    found = pwd::find_by_uid(linux_syscalls::getuid(), &entry, storage.span());
  }
  if (!found.has_value() || !found.value())
    return ENXIO;
  return copy_out(entry.pw_name, buf, bufsize);
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
