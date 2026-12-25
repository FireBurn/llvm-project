//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Mapping a module's PT_LOAD segments into memory
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_MAP_SEGMENTS_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_MAP_SEGMENTS_H

#include "hdr/elf_macros.h"
#include "hdr/elf_proxy.h"
#include "hdr/errno_macros.h"
#include "hdr/link_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_mman_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_link_map.h"
#include "src/__support/CPP/algorithm.h"
#include "src/__support/CPP/bit.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/munmap.h"
#include "src/__support/elf/load_layout.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// A module that has been mapped into this process.
struct MappedModule {
  void *reservation = nullptr;
  size_t reservation_size = 0;
  ElfW(Addr) load_bias = 0;
  // The path the module was loaded from, held inside the reservation so that
  // it lasts exactly as long as the module does. Null where the path was too
  // long to keep.
  const char *name = nullptr;
  // The generation of the module set that opening this reached. An index
  // freed by dlclose goes to the next dlopen, and a thread compares this with
  // when it made its block for the index to tell whether the block was made
  // for this module or for one that used to be there.
  size_t generation = 0;
  // Opened with RTLD_LOCAL, so outside the global scope: a lookup through
  // RTLD_DEFAULT does not see it, and only a module that needs it does.
  bool local = false;
  // The next three sit in what would be padding, as programs already linked
  // know the layout.
  //
  // Opened later, but with a place in every thread's static block.
  bool static_tls = false;
  // Closed, and its finalisers run, but something opened since keeps it from
  // being unmapped. Opening it again initialises it again.
  bool finalised = false;
  // The index of the module this was first loaded for, whose DT_RPATH applies
  // to what this one needs.
  uint32_t loaded_by = 0;
  // The linker namespace the module was loaded into. Null for the default
  // one, which is where everything the startup linker loaded is.
  void *ns = nullptr;
  // Loaded into memory the caller reserved, which is theirs again, still
  // reserved, when the module goes.
  bool in_caller_space = false;
  // Never unloaded: dlopen was given RTLD_NODELETE, or the object says it is
  // not to be (DF_1_NODELETE). Code in it may be running when dlclose is
  // called for it, and objects of its types may outlive the call.
  bool nodelete = false;
  // Opened by name with RTLD_GLOBAL, so in the global group.
  bool opened_global = false;
  // The index of the object whose opening loaded this one. It sits in what
  // would be padding, as programs already linked know the layout.
  uint32_t opened_by = 0;
  // The file it was mapped from, for an object that is a file of its own. For
  // one inside a larger file the inode is zero and the device is what
  // embedded_id gives. Both are zero for what the kernel mapped.
  uint64_t device = 0;
  uint64_t inode = 0;
};

// Memory a caller reserved for an object to be placed in.
struct Placement {
  void *address = nullptr;
  size_t room = 0;
  // Whether an object which does not fit may go elsewhere.
  bool only_a_hint = false;
};

// Where the module's link_map goes, which lasts as long as the module does.
// Only for a module that map_segments mapped.
LIBC_INLINE struct link_map *link_map_in(const MappedModule &module,
                                         size_t page_size) {
  return reinterpret_cast<struct link_map *>(
      static_cast<char *>(module.reservation) + module.reservation_size -
      page_size);
}

LIBC_INLINE void unmap_module(const MappedModule &module) {
  if (module.reservation == nullptr)
    return;
  if (module.in_caller_space)
    linux_syscalls::mmap(module.reservation, module.reservation_size, PROT_NONE,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
  else
    linux_syscalls::munmap(module.reservation, module.reservation_size);
}

LIBC_INLINE int segment_protection(ElfW(Word) flags) {
  int prot = 0;
  if (flags & PF_R)
    prot |= PROT_READ;
  if (flags & PF_W)
    prot |= PROT_WRITE;
  if (flags & PF_X)
    prot |= PROT_EXEC;
  return prot;
}

// Maps every PT_LOAD segment of an open module into one contiguous region.
//
// The whole span is reserved first with a single PROT_NONE mapping and the
// segments are then placed inside it. Mapping them one at a time would let
// something else take an address in the middle of the range, and the segments
// have to keep their relative offsets for the module's own relocations to be
// correct.
//
// `file_offset` is where in the file the object starts, which is not zero for
// one stored in an archive, and has to be a whole number of pages.
//
// A page of its own past the segments holds what a debugger and dlinfo are
// given to describe the module, and a copy of `path`. The string a caller
// passes in is often a buffer it is about to reuse or release, and the module
// has to be able to say where it came from for as long as it is loaded.
//
// On failure the reservation is released, so a caller never has to unmap a
// partially built module.
LIBC_INLINE ErrorOr<MappedModule>
map_segments(int fd, const ElfW(Phdr) * phdrs, ElfW(Half) phnum,
             size_t page_size, const char *path, off_t file_offset = 0,
             const Placement *placement = nullptr) {
  LoadLayout layout(phdrs, phnum);
  const size_t alignment = cpp::max<size_t>(layout.alignment(), page_size);
  if (layout.empty() || !layout.well_formed(page_size) ||
      !cpp::has_single_bit(alignment))
    return Error(ENOEXEC);

  const size_t span = layout.reservation_size(page_size);
  const size_t total = span + page_size;
  const bool placed = placement != nullptr && total <= placement->room;
  if (!placed && placement != nullptr && !placement->only_a_hint)
    return Error(ENOMEM);
  // mmap aligns to a page only. A segment that needs more gets it by reserving
  // that much extra and giving back what is left at both ends. The caller
  // chose the address of a placement, so that is used as it is.
  const size_t extra = placed ? 0 : alignment - page_size;
  if (extra > SIZE_MAX - total)
    return Error(ENOMEM);
  auto reservation = linux_syscalls::mmap(
      placed ? placement->address : nullptr, total + extra, PROT_NONE,
      MAP_PRIVATE | MAP_ANONYMOUS | (placed ? MAP_FIXED : 0), -1, 0);
  if (!reservation.has_value())
    return Error(reservation.error());

  const ElfW(Addr) first =
      LoadLayout::page_align_down(layout.first_vaddr(), page_size);
  ElfW(Addr) base = reinterpret_cast<ElfW(Addr)>(reservation.value());
  if (extra != 0) {
    // The load bias has to be a multiple of the alignment.
    const size_t before = (first - base) & (alignment - 1);
    if (before != 0)
      linux_syscalls::munmap(reinterpret_cast<void *>(base), before);
    base += before;
    if (before != extra)
      linux_syscalls::munmap(reinterpret_cast<void *>(base + total),
                             extra - before);
  }
  const ElfW(Addr) bias = base - first;

  auto fail = [&](int error) -> ErrorOr<MappedModule> {
    MappedModule partial;
    partial.reservation = reinterpret_cast<void *>(base);
    partial.reservation_size = total;
    partial.in_caller_space = placed;
    unmap_module(partial);
    return Error(error);
  };

  // How far the segments mapped so far reach, so that a segment which shares
  // a page with the one before it does not map over what is already there.
  ElfW(Addr) mapped_to = 0;

  for (ElfW(Half) i = 0; i < phnum; ++i) {
    const ElfW(Phdr) &phdr = phdrs[i];
    if (phdr.p_type != PT_LOAD || phdr.p_memsz == 0)
      continue;

    const int prot = segment_protection(phdr.p_flags);
    const ElfW(Addr) start =
        LoadLayout::page_align_down(bias + phdr.p_vaddr, page_size);
    // The file offset has to be aligned by the same amount the address was.
    const ElfW(Off) offset =
        phdr.p_offset -
        (phdr.p_vaddr - LoadLayout::page_align_down(phdr.p_vaddr, page_size));
    const ElfW(Addr) file_end = bias + phdr.p_vaddr + phdr.p_filesz;

    if (phdr.p_filesz != 0) {
      const size_t length =
          LoadLayout::page_align_up(file_end, page_size) - start;
      auto mapped =
          linux_syscalls::mmap(reinterpret_cast<void *>(start), length, prot,
                               MAP_PRIVATE | MAP_FIXED, fd,
                               file_offset + static_cast<off_t>(offset));
      if (!mapped.has_value())
        return fail(mapped.error());
      mapped_to = start + length;
    }

    if (phdr.p_memsz <= phdr.p_filesz)
      continue;

    // Anything past p_filesz is .bss. The remainder of the last file backed
    // page still holds whatever the file had there, so it is zeroed, and any
    // whole pages beyond it are mapped anonymously.
    if (phdr.p_filesz != 0 && (prot & PROT_WRITE) != 0) {
      const ElfW(Addr) page_end =
          LoadLayout::page_align_up(file_end, page_size);
      for (ElfW(Addr) p = file_end; p < page_end; ++p)
        *reinterpret_cast<unsigned char *>(p) = 0;
    }

    // A segment with nothing in the file behind it is all .bss, and the page
    // its first byte falls in is its own to map: rounding up from where the
    // file part ended would skip that page and leave the segment with no
    // memory at all. Where an earlier segment already reached into that page,
    // the mapping starts after it instead of over it.
    ElfW(Addr) bss_start = phdr.p_filesz != 0
                               ? LoadLayout::page_align_up(file_end, page_size)
                               : start;
    if (bss_start < mapped_to)
      bss_start = mapped_to;
    const ElfW(Addr) bss_end = LoadLayout::page_align_up(
        bias + phdr.p_vaddr + phdr.p_memsz, page_size);
    if (bss_end > bss_start) {
      auto zeroed = linux_syscalls::mmap(
          reinterpret_cast<void *>(bss_start), bss_end - bss_start, prot,
          MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
      if (!zeroed.has_value())
        return fail(zeroed.error());
      mapped_to = bss_end;
    }
  }

  auto own_page = linux_syscalls::mmap(
      reinterpret_cast<void *>(base + span), page_size, PROT_READ | PROT_WRITE,
      MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
  if (!own_page.has_value())
    return fail(own_page.error());

  const char *stored = nullptr;
  if (path != nullptr) {
    char *out = reinterpret_cast<char *>(base + span) + sizeof(link_map);
    const size_t room = page_size - sizeof(link_map);
    size_t i = 0;
    for (; path[i] != '\0' && i + 1 < room; ++i)
      out[i] = path[i];
    out[i] = '\0';
    // A path with no room to be kept whole is better left unnamed than
    // truncated: a truncated name could compare equal to another module's.
    if (path[i] == '\0')
      stored = out;
  }

  MappedModule module;
  module.reservation = reinterpret_cast<void *>(base);
  module.reservation_size = total;
  module.load_bias = bias;
  module.name = stored;
  module.in_caller_space = placed;
  return module;
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_MAP_SEGMENTS_H
