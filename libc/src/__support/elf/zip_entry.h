//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Finding a shared object stored inside a zip archive, which Android names
/// as "archive!/path/in/it" and loads without extracting.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_ZIP_ENTRY_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_ZIP_ENTRY_H

#include "hdr/errno_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/off_t.h"
#include "hdr/types/size_t.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/lseek.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/pread.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

// Where "!/" starts in `path`, or null for a path to a plain file.
LIBC_INLINE const char *zip_separator(const char *path) {
  for (; path[0] != '\0'; ++path)
    if (path[0] == '!' && path[1] == '/')
      return path;
  return nullptr;
}

namespace zip {

LIBC_INLINE uint32_t read16(const unsigned char *p) {
  return static_cast<uint32_t>(p[0]) | static_cast<uint32_t>(p[1]) << 8;
}

LIBC_INLINE uint32_t read32(const unsigned char *p) {
  return read16(p) | read16(p + 2) << 16;
}

LIBC_INLINE bool read_at(int fd, off_t offset, void *out, size_t size) {
  unsigned char *to = static_cast<unsigned char *>(out);
  while (size != 0) {
    auto n = linux_syscalls::pread(fd, to, size, offset);
    if (!n.has_value() && n.error() == EINTR)
      continue;
    if (!n.has_value() || n.value() <= 0)
      return false;
    to += n.value();
    offset += n.value();
    size -= static_cast<size_t>(n.value());
  }
  return true;
}

constexpr uint32_t END_SIGNATURE = 0x06054b50;
constexpr uint32_t CENTRAL_SIGNATURE = 0x02014b50;
constexpr uint32_t LOCAL_SIGNATURE = 0x04034b50;
constexpr size_t END_SIZE = 22;
constexpr size_t CENTRAL_SIZE = 46;
constexpr size_t LOCAL_SIZE = 30;
// The archive comment which may follow the end record is at most this long.
constexpr size_t MAX_COMMENT = 0xffff;
constexpr size_t CHUNK = 512;

} // namespace zip

// The offset in the archive open on `fd` at which the contents of `name`
// begin. Only an entry which can be mapped as it is will do: stored rather
// than compressed, and starting on a page boundary. Zip64 archives are not
// read.
LIBC_INLINE ErrorOr<off_t> find_zip_entry(int fd, const char *name,
                                          size_t page_size) {
  auto end_of_file = linux_syscalls::lseek(fd, 0, SEEK_END);
  if (!end_of_file.has_value())
    return Error(end_of_file.error());
  const off_t size = end_of_file.value();
  if (size < static_cast<off_t>(zip::END_SIZE))
    return Error(ENOEXEC);

  // The end record is searched for backwards, a piece at a time, as it is
  // followed only by the comment.
  const off_t last = size - static_cast<off_t>(zip::END_SIZE);
  const off_t first = last > static_cast<off_t>(zip::MAX_COMMENT)
                          ? last - static_cast<off_t>(zip::MAX_COMMENT)
                          : 0;
  unsigned char buffer[zip::CHUNK];
  unsigned char end[zip::END_SIZE];
  bool found = false;
  for (off_t top = last + 1; top > first && !found;) {
    const off_t bottom = top - first > static_cast<off_t>(zip::CHUNK - 3)
                             ? top - static_cast<off_t>(zip::CHUNK - 3)
                             : first;
    // Three bytes more, so that a signature across two pieces is seen.
    const size_t count = static_cast<size_t>(top - bottom) + 3;
    if (!zip::read_at(fd, bottom, buffer, count))
      return Error(ENOEXEC);
    for (size_t i = count - 3; i > 0 && !found; --i) {
      if (zip::read32(buffer + i - 1) != zip::END_SIGNATURE)
        continue;
      const off_t at = bottom + static_cast<off_t>(i - 1);
      if (!zip::read_at(fd, at, end, sizeof(end)))
        return Error(ENOEXEC);
      // The comment has to account for everything after the record.
      found = at + static_cast<off_t>(zip::END_SIZE + zip::read16(end + 20)) ==
              size;
    }
    top = bottom;
  }
  if (!found)
    return Error(ENOEXEC);

  size_t length = 0;
  while (name[length] != '\0')
    ++length;

  const uint32_t entries = zip::read16(end + 10);
  off_t at = static_cast<off_t>(zip::read32(end + 16));
  for (uint32_t i = 0; i < entries; ++i) {
    unsigned char central[zip::CENTRAL_SIZE];
    if (!zip::read_at(fd, at, central, sizeof(central)) ||
        zip::read32(central) != zip::CENTRAL_SIGNATURE)
      return Error(ENOEXEC);
    const uint32_t name_length = zip::read16(central + 28);
    bool same = name_length == length;
    for (size_t done = 0; same && done < length;) {
      const size_t count =
          length - done < zip::CHUNK ? length - done : zip::CHUNK;
      if (!zip::read_at(fd, at + static_cast<off_t>(zip::CENTRAL_SIZE + done),
                        buffer, count))
        return Error(ENOEXEC);
      for (size_t k = 0; k < count; ++k)
        same = same && buffer[k] == static_cast<unsigned char>(name[done + k]);
      done += count;
    }
    if (!same) {
      at += static_cast<off_t>(zip::CENTRAL_SIZE + name_length +
                               zip::read16(central + 30) +
                               zip::read16(central + 32));
      continue;
    }

    // Stored, that is, and not compressed.
    if (zip::read16(central + 10) != 0)
      return Error(ENOEXEC);
    const off_t local_at = static_cast<off_t>(zip::read32(central + 42));
    unsigned char local[zip::LOCAL_SIZE];
    if (!zip::read_at(fd, local_at, local, sizeof(local)) ||
        zip::read32(local) != zip::LOCAL_SIGNATURE)
      return Error(ENOEXEC);
    // The local header has its own extra field, which is what an archive is
    // padded with to align the contents.
    const off_t data = local_at + static_cast<off_t>(zip::LOCAL_SIZE +
                                                     zip::read16(local + 26) +
                                                     zip::read16(local + 28));
    if (data % static_cast<off_t>(page_size) != 0)
      return Error(ENOEXEC);
    return data;
  }
  return Error(ENOENT);
}

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_ZIP_ENTRY_H
