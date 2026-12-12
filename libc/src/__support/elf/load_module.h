//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Loading a shared object from a file
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_LOAD_MODULE_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_LOAD_MODULE_H

#include "hdr/elf_macros.h"
#include "hdr/elf_proxy.h"
#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/link_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/off_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/OSUtil/linux/stat/stat_at.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/lseek.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/read.h"
#include "src/__support/elf/map_segments.h"
#include "src/__support/elf/module.h"
#include "src/__support/elf/zip_entry.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/architectures.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// A shared object that has been mapped and had its own relocations applied.
//
// It is not linked against anything yet: symbols it imports from other modules
// still need binding, which needs the rest of the module set.
struct LoadedModule {
  MappedModule mapping;
  Module module;
  // Where the file says execution starts, and its program headers as mapped.
  ElfW(Addr) entry = 0;
  const ElfW(Phdr) *phdrs = nullptr;
  ElfW(Half) phnum = 0;
};

#ifdef __LP64__
constexpr unsigned char ELFCLASS_NATIVE = ELFCLASS64;
#else
constexpr unsigned char ELFCLASS_NATIVE = ELFCLASS32;
#endif

#if defined(LIBC_TARGET_ARCH_IS_X86_64)
constexpr ElfW(Half) MACHINE_NATIVE = EM_X86_64;
#elif defined(LIBC_TARGET_ARCH_IS_AARCH64)
constexpr ElfW(Half) MACHINE_NATIVE = EM_AARCH64;
#elif defined(LIBC_TARGET_ARCH_IS_ANY_RISCV)
constexpr ElfW(Half) MACHINE_NATIVE = EM_RISCV;
#elif defined(LIBC_TARGET_ARCH_IS_ARM)
constexpr ElfW(Half) MACHINE_NATIVE = EM_ARM;
#else
// No loader runs on this architecture, so no file is one it can load.
constexpr ElfW(Half) MACHINE_NATIVE = EM_NONE;
#endif

// The largest program header table this will read, so a malformed file cannot
// ask for an unbounded stack buffer.
constexpr ElfW(Half) MAX_PHNUM = 128;

LIBC_INLINE bool is_loadable_elf(const ElfW(Ehdr) & header) {
  return header.e_ident[EI_MAG0] == ELFMAG0 &&
         header.e_ident[EI_MAG1] == ELFMAG1 &&
         header.e_ident[EI_MAG2] == ELFMAG2 &&
         header.e_ident[EI_MAG3] == ELFMAG3 &&
         header.e_ident[EI_CLASS] == ELFCLASS_NATIVE &&
         header.e_ident[EI_DATA] == ELFDATA2LSB &&
         header.e_machine == MACHINE_NATIVE &&
         (header.e_type == ET_DYN || header.e_type == ET_EXEC) &&
         header.e_phentsize == sizeof(ElfW(Phdr)) && header.e_phnum != 0 &&
         header.e_phnum <= MAX_PHNUM;
}

// Where an object comes from and goes, when that is not just its path and
// wherever there is room.
struct LoadSource {
  // An open file to load from instead of opening the path, or -1. The caller
  // keeps it open.
  int fd = -1;
  off_t fd_offset = 0;
  const Placement *placement = nullptr;
};

// Stands for an object which starts at `offset` in a larger file. The record of
// a module has no room for the file and the offset, as programs already linked
// know its layout, so this is a 64-bit hash of them, and equal ones are taken
// for the same object. It is never zero.
LIBC_INLINE uint64_t embedded_id(const struct stat &file, off_t offset) {
  const uint64_t parts[] = {static_cast<uint64_t>(file.st_dev),
                            static_cast<uint64_t>(file.st_ino),
                            static_cast<uint64_t>(offset)};
  uint64_t id = 0xcbf29ce484222325;
  for (uint64_t part : parts) {
    id = (id ^ part) * 0x9e3779b97f4a7c15;
    id ^= id >> 32;
  }
  return id != 0 ? id : 1;
}

// Opens `path` and maps it, applying nothing. The caller owns the mapping and
// releases it with unmap_module. With `shared_object_only` a file that has to
// be mapped at the address it was linked for is refused, since this places
// everything wherever there is room.
LIBC_INLINE ErrorOr<LoadedModule>
map_module(const char *path, size_t page_size, bool shared_object_only = false,
           const LoadSource *source = nullptr) {
  // "archive!/entry" is an object stored inside a zip file.
  constexpr size_t MAX_ARCHIVE_PATH = 4096;
  char archive[MAX_ARCHIVE_PATH];
  const bool given = source != nullptr && source->fd >= 0;
  const char *separator = given ? nullptr : zip_separator(path);
  if (separator != nullptr) {
    const size_t size = static_cast<size_t>(separator - path);
    if (size >= sizeof(archive))
      return Error(ENOEXEC);
    for (size_t i = 0; i < size; ++i)
      archive[i] = path[i];
    archive[size] = '\0';
  }

  ErrorOr<int> fd =
      given ? ErrorOr<int>(source->fd)
            : linux_syscalls::open(separator != nullptr ? archive : path,
                                   O_RDONLY | O_CLOEXEC, 0);
  if (!fd.has_value())
    return Error(fd.error());

  auto close_fd = [&] {
    if (!given)
      linux_syscalls::close(fd.value());
  };

  // Where in the file the object starts.
  off_t start = given ? source->fd_offset : 0;
  if (given &&
      (start % static_cast<off_t>(page_size) != 0 ||
       !linux_syscalls::lseek(fd.value(), start, SEEK_SET).has_value()))
    return Error(ENOEXEC);
  if (separator != nullptr) {
    auto found = find_zip_entry(fd.value(), separator + 2, page_size);
    if (!found.has_value() ||
        !linux_syscalls::lseek(fd.value(), found.value(), SEEK_SET)
             .has_value()) {
      close_fd();
      return Error(ENOEXEC);
    }
    start = found.value();
  }

  ElfW(Ehdr) header;
  auto header_read = linux_syscalls::read(fd.value(), &header, sizeof(header));
  if (!header_read.has_value() ||
      static_cast<size_t>(header_read.value()) != sizeof(header)) {
    close_fd();
    return Error(ENOEXEC);
  }
  if (!is_loadable_elf(header) ||
      (shared_object_only && header.e_type != ET_DYN)) {
    close_fd();
    return Error(ENOEXEC);
  }

  ElfW(Phdr) phdrs[MAX_PHNUM];
  const size_t phdrs_size = header.e_phnum * sizeof(ElfW(Phdr));
  if (!linux_syscalls::lseek(
           fd.value(), start + static_cast<off_t>(header.e_phoff), SEEK_SET)
           .has_value()) {
    close_fd();
    return Error(ENOEXEC);
  }
  auto phdrs_read = linux_syscalls::read(fd.value(), phdrs, phdrs_size);
  if (!phdrs_read.has_value() ||
      static_cast<size_t>(phdrs_read.value()) != phdrs_size) {
    close_fd();
    return Error(ENOEXEC);
  }

  auto mapped =
      map_segments(fd.value(), phdrs, header.e_phnum, page_size, path, start,
                   source != nullptr ? source->placement : nullptr);
  struct stat file;
  const bool known =
      mapped.has_value() &&
      internal::stat_at(fd.value(), "", AT_EMPTY_PATH, &file).has_value();
  close_fd();
  if (!mapped.has_value())
    return Error(mapped.error());

  LoadedModule loaded;
  loaded.mapping = mapped.value();
  if (known && start == 0) {
    loaded.mapping.device = file.st_dev;
    loaded.mapping.inode = file.st_ino;
  } else if (known) {
    loaded.mapping.device = embedded_id(file, start);
  }

  // Describe the module through its mapped program headers rather than the
  // copy read from the file, so the description stays valid for as long as
  // the mapping does.
  //
  // The table is not always at the same address as its file offset: a linker
  // can put it after the other segments, in a segment of its own, and
  // PT_PHDR says where that lands in memory. Without one, the segment that
  // holds the table does.
  ElfW(Addr) phdrs_vaddr = header.e_phoff;
  for (ElfW(Half) i = 0; i < header.e_phnum; ++i) {
    if (phdrs[i].p_type == PT_PHDR) {
      phdrs_vaddr = phdrs[i].p_vaddr;
      break;
    }
    if (phdrs[i].p_type == PT_LOAD && phdrs[i].p_offset <= header.e_phoff &&
        header.e_phoff - phdrs[i].p_offset < phdrs[i].p_filesz)
      phdrs_vaddr = phdrs[i].p_vaddr + (header.e_phoff - phdrs[i].p_offset);
  }
  const ElfW(Phdr) *mapped_phdrs = reinterpret_cast<const ElfW(Phdr) *>(
      loaded.mapping.load_bias + phdrs_vaddr);
  loaded.module = Module(mapped_phdrs, header.e_phnum, loaded.mapping.load_bias,
                         loaded.mapping.name);
  loaded.entry = loaded.mapping.load_bias + header.e_entry;
  loaded.phdrs = mapped_phdrs;
  loaded.phnum = header.e_phnum;
  return loaded;
}

// Opens `path`, maps it, and applies the relocations it can resolve on its
// own. The caller owns the mapping and releases it with unmap_module.
LIBC_INLINE ErrorOr<LoadedModule>
load_module(const char *path, size_t page_size,
            const LoadSource *source = nullptr) {
  auto mapped = map_module(path, page_size, false, source);
  if (!mapped.has_value())
    return Error(mapped.error());
  LoadedModule loaded = mapped.value();

  // Relative relocations are the ones a module can apply to itself. Anything
  // that names a symbol needs the other modules to be loaded first.
  if (!loaded.module.expand_android_relocations()) {
    unmap_module(loaded.mapping);
    return Error(ENOEXEC);
  }
  loaded.module.relocations().apply_relative(loaded.mapping.load_bias);
  loaded.module.relr_relocations().apply(loaded.mapping.load_bias);
  return loaded;
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_LOAD_MODULE_H
