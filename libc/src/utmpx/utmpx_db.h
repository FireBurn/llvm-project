//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The utmpx database
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_UTMPX_UTMPX_DB_H
#define LLVM_LIBC_SRC_UTMPX_UTMPX_DB_H

#include "hdr/types/struct_utmpx.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace utmpx_db {

// Changes the file the calls read and write, and ends any iteration, which was
// on the old one. The name is copied. Fails if it is too long.
ErrorOr<void> set_path(const char *file);

// The descriptor the iteration is on, or -1. The record last handed back
// lives here too, since the calls return a pointer into the library.
extern int fd;
extern struct utmpx entry;

// Opens the file if it is not already open, and rewinds it.
ErrorOr<void> rewind();

// Closes it.
void close();

// Reads the next record. Returns false at the end of the file, or if
// nothing could be read.
bool read_next();

// Find the next record that getutxid or getutxline would return, or null.
struct utmpx *find_id(const struct utmpx *id);
struct utmpx *find_line(const struct utmpx *line);

// Replaces the first record with the same id, or adds one if there is none.
// Returns the record that was written.
ErrorOr<struct utmpx *> put(const struct utmpx *utmpx);

// Adds a record to a log, which is a file of its own, so any iteration is left
// alone. There is no way to report a failure.
void append(const char *log, const struct utmpx *utmpx);

} // namespace utmpx_db
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_UTMPX_UTMPX_DB_H
