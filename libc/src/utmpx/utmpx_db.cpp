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

#include "src/utmpx/utmpx_db.h"

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/limits_macros.h"
#include "hdr/stdio_macros.h"
#include "hdr/types/off_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_flock.h"
#include "hdr/types/struct_utmpx.h"
#include "hdr/utmpx_macros.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/fcntl.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/lseek.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/openat.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/read.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/write.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memmove.h"
#include "src/string/string_length.h"

#ifndef LIBC_COPT_UTMPX_FILE_PATH
#define LIBC_COPT_UTMPX_FILE_PATH "/var/run/utmp"
#endif

namespace LIBC_NAMESPACE_DECL {
namespace utmpx_db {

static bool same_id(const char *a, const char *b) {
  for (int i = 0; i < 4; ++i)
    if (a[i] != b[i])
      return false;
  return true;
}

// Whether the record is the one being looked for. A search for one of the
// four kinds of clock or run level record matches on the type alone;
// anything else matches on the inittab entry.
static bool matches(const struct utmpx *record, const struct utmpx *id) {
  switch (id->ut_type) {
  case RUN_LVL:
  case BOOT_TIME:
  case NEW_TIME:
  case OLD_TIME:
    return record->ut_type == id->ut_type;
  case INIT_PROCESS:
  case LOGIN_PROCESS:
  case USER_PROCESS:
  case DEAD_PROCESS:
    switch (record->ut_type) {
    case INIT_PROCESS:
    case LOGIN_PROCESS:
    case USER_PROCESS:
    case DEAD_PROCESS:
      return same_id(record->ut_id, id->ut_id);
    default:
      return false;
    }
  default:
    return false;
  }
}

// The field is not required to be terminated when it fills the array, so
// the comparison stops at the end of it either way.
static bool same_line(const char *a, const char *b) {
  for (int i = 0; i < __UT_LINESIZE; ++i) {
    if (a[i] != b[i])
      return false;
    if (a[i] == '\0')
      return true;
  }
  return true;
}

static ErrorOr<void> write_at(int file, long offset, const struct utmpx *rec) {
  if (ErrorOr<off_t> at = linux_syscalls::lseek(file, offset, SEEK_SET); !at)
    return Error(at.error());
  const char *p = reinterpret_cast<const char *>(rec);
  size_t done = 0;
  while (done < sizeof(*rec)) {
    ErrorOr<ssize_t> n =
        linux_syscalls::write(file, p + done, sizeof(*rec) - done);
    if (!n)
      return Error(n.error());
    if (*n <= 0)
      return Error(EIO);
    done += static_cast<size_t>(*n);
  }
  return {};
}

namespace {

// Keeps other processes from changing the file between the search and the
// write. A file system without locks is used without one.
class FileLock {
  int fd;

  void set(short type) {
    struct flock lock = {};
    lock.l_type = type;
    lock.l_whence = SEEK_SET;
    while (true) {
      const auto result = linux_syscalls::fcntl(fd, F_SETLKW, &lock);
      if (result.has_value() || result.error() != EINTR)
        return;
    }
  }

public:
  explicit FileLock(int fd) : fd(fd) { set(F_WRLCK); }
  ~FileLock() { set(F_UNLCK); }
  FileLock(const FileLock &) = delete;
  FileLock &operator=(const FileLock &) = delete;
};

} // anonymous namespace

static char other_path[PATH_MAX];
static const char *path = LIBC_COPT_UTMPX_FILE_PATH;
int fd = -1;
struct utmpx entry;

ErrorOr<void> set_path(const char *file) {
  const size_t size = internal::string_length(file) + 1;
  if (size > sizeof(other_path))
    return Error(ENAMETOOLONG);
  close();
  inline_memmove(other_path, file, size);
  path = other_path;
  return {};
}

ErrorOr<void> rewind() {
  if (fd < 0) {
    // Read and write, so that pututxline can use the same descriptor, but
    // fall back to reading alone since a program which only looks does not
    // need to be able to write.
    ErrorOr<int> opened =
        linux_syscalls::openat(AT_FDCWD, path, O_RDWR | O_CLOEXEC, 0);
    if (!opened)
      opened = linux_syscalls::openat(AT_FDCWD, path, O_RDONLY | O_CLOEXEC, 0);
    if (!opened)
      return Error(opened.error());
    fd = *opened;
  }
  if (ErrorOr<off_t> start = linux_syscalls::lseek(fd, 0, SEEK_SET); !start)
    return Error(start.error());
  return {};
}

void close() {
  if (fd >= 0)
    linux_syscalls::close(fd);
  fd = -1;
}

bool read_next() {
  if (fd < 0 && !rewind())
    return false;

  // A record is fixed width, and a short read means the file ends part way
  // through one, which is not a record to hand back.
  struct utmpx record;
  char *out = reinterpret_cast<char *>(&record);
  size_t got = 0;
  while (got < sizeof(record)) {
    ErrorOr<ssize_t> n =
        linux_syscalls::read(fd, out + got, sizeof(record) - got);
    if (!n || *n <= 0)
      return false;
    got += static_cast<size_t>(*n);
  }
  entry = record;
  return true;
}

// The search carries on from where the iteration is, rather than starting
// over, which is what lets a caller walk every record with the same id.
struct utmpx *find_id(const struct utmpx *id) {
  if (id == nullptr)
    return nullptr;
  while (read_next())
    if (matches(&entry, id))
      return &entry;
  return nullptr;
}

struct utmpx *find_line(const struct utmpx *line) {
  if (line == nullptr)
    return nullptr;
  while (read_next())
    if ((entry.ut_type == LOGIN_PROCESS || entry.ut_type == USER_PROCESS) &&
        same_line(entry.ut_line, line->ut_line))
      return &entry;
  return nullptr;
}

ErrorOr<struct utmpx *> put(const struct utmpx *utmpx) {
  if (utmpx == nullptr)
    return Error(EINVAL);
  // The caller may pass the record that a search returned, which the search
  // below overwrites.
  const struct utmpx wanted = *utmpx;
  utmpx = &wanted;
  if (ErrorOr<void> opened = rewind(); !opened)
    return Error(opened.error());
  const FileLock lock(fd);

  long offset = -1;
  if (find_id(utmpx) != nullptr) {
    ErrorOr<off_t> after = linux_syscalls::lseek(fd, 0, SEEK_CUR);
    if (after && *after >= static_cast<off_t>(sizeof(*utmpx)))
      offset = *after - static_cast<off_t>(sizeof(*utmpx));
  }

  if (offset < 0) {
    // Nothing matched, so it goes on the end.
    ErrorOr<off_t> end = linux_syscalls::lseek(fd, 0, SEEK_END);
    if (!end)
      return Error(end.error());
    offset = *end;
  }

  if (ErrorOr<void> written = write_at(fd, offset, utmpx); !written)
    return Error(written.error());

  // The record just written is what is handed back, and the iteration is
  // left just past it.
  entry = *utmpx;
  linux_syscalls::lseek(fd, offset + static_cast<long>(sizeof(*utmpx)),
                        SEEK_SET);
  return &entry;
}

void append(const char *log, const struct utmpx *utmpx) {
  if (log == nullptr || utmpx == nullptr)
    return;

  ErrorOr<int> opened =
      linux_syscalls::openat(AT_FDCWD, log, O_WRONLY | O_APPEND | O_CLOEXEC, 0);
  if (!opened)
    return;
  int file = *opened;

  const char *p = reinterpret_cast<const char *>(utmpx);
  size_t done = 0;
  while (done < sizeof(*utmpx)) {
    ErrorOr<ssize_t> n =
        linux_syscalls::write(file, p + done, sizeof(*utmpx) - done);
    if (!n || *n <= 0)
      break;
    done += static_cast<size_t>(*n);
  }
  linux_syscalls::close(file);
}

} // namespace utmpx_db
} // namespace LIBC_NAMESPACE_DECL
