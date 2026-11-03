//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Reading one entry of an account database from a stream the caller opened.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_PWD_STREAM_ENTRY_H
#define LLVM_LIBC_SRC___SUPPORT_PWD_STREAM_ENTRY_H

#include "hdr/errno_macros.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/span.h"
#include "src/__support/File/file.h"
#include "src/__support/File/line_reader.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/pwd/flat_file_db.h"

namespace LIBC_NAMESPACE_DECL {
namespace pwd {

// Reads the next line which is neither blank nor a comment, and returns its
// length. The error is ENOENT at the end of the file. It is ERANGE for a line
// that does not fit, and the stream then goes back to the start of that line,
// so that the caller can try again with more room.
LIBC_INLINE ErrorOr<size_t> read_record(File *file, cpp::span<char> buffer) {
  if (buffer.size() < 2)
    return Error(ERANGE);
  while (true) {
    const auto position = file->tell();
    const auto line = read_line(file, buffer.first(buffer.size() - 1));
    if (!line.has_value())
      return Error(line.error());
    if (line->eof)
      return Error(ENOENT);
    if (line->truncated) {
      if (position.has_value())
        file->seek(position.value(), SEEK_SET);
      return Error(ERANGE);
    }
    if (line->bytes_read == 0 || buffer[0] == '#')
      continue;
    buffer[line->bytes_read] = '\0';
    return line->bytes_read;
  }
}

// Reads the next entry into the buffer. The errors are those of read_record,
// and what the parser says of a line it cannot read.
template <typename EntryType>
LIBC_INLINE ErrorOr<int> read_entry(File *file, EntryType *entry,
                                    cpp::span<char> buffer) {
  const auto position = file->tell();
  const ErrorOr<size_t> length = read_record(file, buffer);
  if (!length.has_value())
    return Error(length.error());
  const auto parsed = parse_line<EntryType>(buffer.first(*length + 1),
                                            buffer.subspan(*length + 1), entry);
  if (parsed.has_value())
    return 0;
  if (parsed.error() == ERANGE && position.has_value())
    file->seek(position.value(), SEEK_SET);
  return Error(parsed.error());
}

// The same, with a buffer that grows until the entry fits.
template <typename EntryType>
LIBC_INLINE ErrorOr<int> read_entry(File *file, EntryType *entry,
                                    DynamicBuffer &buffer) {
  while (true) {
    const auto line = read_line(file, buffer);
    if (!line.has_value())
      return Error(line.error());
    if (line->eof)
      return Error(ENOENT);
    if (line->bytes_read == 0 || buffer.span()[0] == '#')
      continue;
    const size_t size = line->bytes_read + 1;
    if (!buffer.reserve(size))
      return Error(ENOMEM);
    buffer.span()[line->bytes_read] = '\0';
    while (true) {
      const auto parsed = parse_line<EntryType>(
          buffer.span().first(size), buffer.span().subspan(size), entry);
      if (parsed.has_value())
        return 0;
      if (parsed.error() != ERANGE)
        return Error(parsed.error());
      if (!buffer.grow())
        return Error(ENOMEM);
    }
  }
}

} // namespace pwd
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_PWD_STREAM_ENTRY_H
