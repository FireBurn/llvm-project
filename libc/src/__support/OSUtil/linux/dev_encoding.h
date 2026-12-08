//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The encoding of a device number
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_DEV_ENCODING_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_DEV_ENCODING_H

#include "hdr/stdint_proxy.h"
#include "hdr/types/dev_t.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace internal {

static_assert(sizeof(dev_t) == 8, "dev_t must be 64-bit");

// dev_t is encoded as MMMM Mmmm mmmM MMmm, where each M represents 4 bits
// of the major number and m represents 4 bits of the minor number. We don't
// support older systems with smaller dev_t types.

LIBC_INLINE dev_t make_dev(uint32_t major, uint32_t minor) {
  return (static_cast<dev_t>(major & 0x00000fff) << 8) |
         (static_cast<dev_t>(major & 0xfffff000) << 32) |
         (static_cast<dev_t>(minor & 0x000000ff) << 0) |
         (static_cast<dev_t>(minor & 0xffffff00) << 12);
}

LIBC_INLINE uint32_t dev_major(dev_t dev) {
  return static_cast<uint32_t>(((dev >> 8) & 0x00000fff) |
                               ((dev >> 32) & 0xfffff000));
}

LIBC_INLINE uint32_t dev_minor(dev_t dev) {
  return static_cast<uint32_t>(((dev >> 0) & 0x000000ff) |
                               ((dev >> 12) & 0xffffff00));
}

} // namespace internal
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_LINUX_DEV_ENCODING_H
