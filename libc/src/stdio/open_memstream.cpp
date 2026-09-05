//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of open_memstream.
///
//===----------------------------------------------------------------------===//

#include "src/stdio/open_memstream.h"

#include "hdr/errno_macros.h"
#include "hdr/func/realloc.h"
#include "hdr/stdint_proxy.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/FILE.h"
#include "hdr/types/off_t.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/limits.h"
#include "src/__support/CPP/new.h"
#include "src/__support/File/file.h"
#include "src/__support/File/platform_file.h"
#include "src/__support/alloc-checker.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/memory_utils/inline_memset.h"

namespace LIBC_NAMESPACE_DECL {

namespace {

// The block belongs to the caller, who frees it. It moves when it grows, so
// the variables of the caller are updated after every write and seek.
class MemStream : public CustomFile {
  char **user_buf;
  size_t *user_size;
  char *memory = nullptr;
  size_t capacity = 0;
  size_t position = 0;
  size_t length = 0;

  static FileIOResult stream_write(File *f, const void *data, size_t size) {
    auto *ms = static_cast<MemStream *>(f);
    if (size == 0)
      return 0;
    if (ms->position > cpp::numeric_limits<size_t>::max() - size - 1 ||
        !ms->reserve(ms->position + size + 1))
      return {0, ENOMEM};
    inline_memcpy(ms->memory + ms->position, data, size);
    ms->position += size;
    if (ms->position > ms->length)
      ms->length = ms->position;
    ms->publish();
    return size;
  }

  static ErrorOr<off_t> stream_seek(File *f, off_t offset, int whence) {
    auto *ms = static_cast<MemStream *>(f);
    off_t base;
    switch (whence) {
    case SEEK_SET:
      base = 0;
      break;
    case SEEK_CUR:
      base = static_cast<off_t>(ms->position);
      break;
    case SEEK_END:
      base = static_cast<off_t>(ms->length);
      break;
    default:
      return Error(EINVAL);
    }
    if (offset < -base)
      return Error(EINVAL);
    if (offset > cpp::numeric_limits<off_t>::max() - 1 - base)
      return Error(EOVERFLOW);

    // A gap after the end reads as zeros.
    size_t target = static_cast<size_t>(base + offset);
    if (target > ms->length) {
      if (!ms->reserve(target + 1))
        return Error(ENOMEM);
      inline_memset(ms->memory + ms->length, 0, target + 1 - ms->length);
    }
    ms->position = target;
    ms->publish();
    return static_cast<off_t>(target);
  }

  static int stream_close(File *f) {
    static_cast<MemStream *>(f)->publish();
    return 0;
  }

  static void stream_destroy(File *f) { delete static_cast<MemStream *>(f); }

  static constexpr File::Ops MEM_STREAM_OPS{
      &stream_write, nullptr, &stream_seek, &stream_close, &stream_destroy};

  // Makes room for |needed| bytes, which include the terminator.
  bool reserve(size_t needed) {
    if (needed <= capacity)
      return true;
    constexpr size_t MIN_CAPACITY = 64;
    size_t grown = capacity == 0 ? MIN_CAPACITY : capacity;
    while (grown < needed) {
      if (grown > cpp::numeric_limits<size_t>::max() / 2)
        return false;
      grown *= 2;
    }
    void *bigger = ::realloc(memory, grown);
    if (bigger == nullptr)
      return false;
    memory = static_cast<char *>(bigger);
    capacity = grown;
    return true;
  }

  // The size that the caller sees is the smaller of the length and the
  // position, and the position never exceeds the length by more than a gap that
  // has not been written yet.
  void publish() {
    memory[length > position ? length : position] = '\0';
    *user_buf = memory;
    *user_size = position < length ? position : length;
  }

public:
  MemStream(char **bufp, size_t *sizep, uint8_t *buffer, size_t bufsize)
      : CustomFile(&MEM_STREAM_OPS, buffer, bufsize, _IONBF,
                   /*owned=*/true, FileMode::WRITE_MODE),
        user_buf(bufp), user_size(sizep) {}

  bool start() {
    if (!reserve(1))
      return false;
    publish();
    return true;
  }
};

} // anonymous namespace

LLVM_LIBC_FUNCTION(::FILE *, open_memstream, (char **bufp, size_t *sizep)) {
  if (bufp == nullptr || sizep == nullptr) {
    libc_errno = EINVAL;
    return nullptr;
  }

  AllocChecker ac;
  uint8_t *buffer = new (ac) uint8_t[File::DEFAULT_BUFFER_SIZE];
  if (!ac) {
    libc_errno = ENOMEM;
    return nullptr;
  }

  auto *stream =
      new (ac) MemStream(bufp, sizep, buffer, File::DEFAULT_BUFFER_SIZE);
  if (!ac) {
    delete[] buffer;
    libc_errno = ENOMEM;
    return nullptr;
  }
  if (!stream->start()) {
    delete[] buffer;
    delete stream;
    libc_errno = ENOMEM;
    return nullptr;
  }

  return reinterpret_cast<::FILE *>(stream);
}

} // namespace LIBC_NAMESPACE_DECL
