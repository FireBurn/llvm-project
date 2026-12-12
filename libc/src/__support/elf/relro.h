//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The part of a shared object which is only written while it is relocated
/// (PT_GNU_RELRO): making it read-only afterwards, and Android's sharing of it
/// between processes through a file.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_RELRO_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_RELRO_H

#include "hdr/elf_macros.h"
#include "hdr/elf_proxy.h"
#include "hdr/link_macros.h"
#include "hdr/stdio_macros.h"
#include "hdr/sys_mman_macros.h"
#include "hdr/types/off_t.h"
#include "hdr/types/size_t.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/lseek.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mprotect.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/munmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/pwrite.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// Calls `visit(start, length)` for the whole pages of each PT_GNU_RELRO
// segment. A page the segment only partly covers also holds data which stays
// writable, so the end is rounded down.
template <typename Visit>
LIBC_INLINE bool for_each_relro(const ElfW(Phdr) * phdrs, ElfW(Half) phnum,
                                ElfW(Addr) load_bias, size_t page_size,
                                Visit &&visit) {
  const ElfW(Addr) mask = ~static_cast<ElfW(Addr)>(page_size - 1);
  for (ElfW(Half) i = 0; i < phnum; ++i) {
    if (phdrs[i].p_type != PT_GNU_RELRO)
      continue;
    const ElfW(Addr) start = (load_bias + phdrs[i].p_vaddr) & mask;
    const ElfW(Addr) end =
        (load_bias + phdrs[i].p_vaddr + phdrs[i].p_memsz) & mask;
    if (end > start && !visit(start, static_cast<size_t>(end - start)))
      return false;
  }
  return true;
}

// Replaces `length` bytes at `address` with the same bytes of the file.
LIBC_INLINE bool map_over(ElfW(Addr) address, size_t length, int fd,
                          off_t offset) {
  return linux_syscalls::mmap(reinterpret_cast<void *>(address), length,
                              PROT_READ, MAP_PRIVATE | MAP_FIXED, fd, offset)
      .has_value();
}

LIBC_INLINE bool protect_relro(const ElfW(Phdr) * phdrs, ElfW(Half) phnum,
                               ElfW(Addr) load_bias, size_t page_size) {
  return for_each_relro(
      phdrs, phnum, load_bias, page_size, [](ElfW(Addr) start, size_t length) {
        return linux_syscalls::mprotect(reinterpret_cast<void *>(start), length,
                                        PROT_READ)
            .has_value();
      });
}

// Writes the segments to `fd` at `offset`, which is advanced past them, and
// maps what was written in their place.
LIBC_INLINE bool write_relro(const ElfW(Phdr) * phdrs, ElfW(Half) phnum,
                             ElfW(Addr) load_bias, size_t page_size, int fd,
                             off_t &offset) {
  return for_each_relro(
      phdrs, phnum, load_bias, page_size, [&](ElfW(Addr) start, size_t length) {
        for (size_t done = 0; done < length;) {
          auto n = linux_syscalls::pwrite(
              fd, reinterpret_cast<const char *>(start) + done, length - done,
              offset + static_cast<off_t>(done));
          if (!n.has_value() || n.value() <= 0)
            return false;
          done += static_cast<size_t>(n.value());
        }
        if (!map_over(start, length, fd, offset))
          return false;
        offset += static_cast<off_t>(length);
        return true;
      });
}

// Maps from `fd`, which another process filled with write_relro, every page
// which holds just what is here already, so that the two share it. A page
// which differs keeps its own copy.
LIBC_INLINE bool use_relro(const ElfW(Phdr) * phdrs, ElfW(Half) phnum,
                           ElfW(Addr) load_bias, size_t page_size, int fd,
                           off_t &offset) {
  auto end_of_file = linux_syscalls::lseek(fd, 0, SEEK_END);
  if (!end_of_file.has_value())
    return false;
  const off_t size = end_of_file.value();
  return for_each_relro(
      phdrs, phnum, load_bias, page_size, [&](ElfW(Addr) start, size_t length) {
        if (offset + static_cast<off_t>(length) > size) {
          offset += static_cast<off_t>(length);
          return true;
        }
        auto file = linux_syscalls::mmap(nullptr, length, PROT_READ,
                                         MAP_PRIVATE, fd, offset);
        if (!file.has_value())
          return false;
        const char *theirs = static_cast<const char *>(file.value());
        const char *ours = reinterpret_cast<const char *>(start);
        bool ok = true;
        for (size_t page = 0; ok && page < length; page += page_size) {
          bool same = true;
          for (size_t i = 0; same && i < page_size; ++i)
            same = ours[page + i] == theirs[page + i];
          if (same)
            ok = map_over(start + page, page_size, fd,
                          offset + static_cast<off_t>(page));
        }
        linux_syscalls::munmap(file.value(), length);
        offset += static_cast<off_t>(length);
        return ok;
      });
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_RELRO_H
