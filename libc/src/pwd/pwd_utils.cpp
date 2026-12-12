//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Helper functions for pwd.
///
//===----------------------------------------------------------------------===//

#include "src/pwd/pwd_utils.h"
#include "hdr/errno_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_passwd.h"
#include "src/__support/CPP/span.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/nss/dispatch.h"
#include "src/__support/nss/lookup.h"
#include "src/__support/pwd/flat_file_db.h"
#include "src/string/string_utils.h"
#if defined(__ANDROID__)
#include "src/__support/pwd/android_ids.h"
#endif

#ifndef LIBC_COPT_PWD_FILE_PATH
#define LIBC_COPT_PWD_FILE_PATH "/etc/passwd"
#endif

namespace LIBC_NAMESPACE_DECL {
namespace pwd {

ErrorOr<struct passwd> parse_passwd_line(char *line) {
  if (!line)
    return Error(EINVAL);

  struct passwd pwd;
  size_t len = internal::string_length(line);
  auto res = parse_line(cpp::span<char>(line, len + 1), {}, &pwd);
  if (!res.has_value())
    return Error(res.error());

  return pwd;
}

// Exposed via TESTONLY_set_passwd_path for unit testing to direct operations
// to hermetic temporary files.
static const char *passwd_file_path = LIBC_COPT_PWD_FILE_PATH;

static LIBC_CONSTINIT FlatFileDatabase<struct passwd>
    db(LIBC_COPT_PWD_FILE_PATH);
// Note: These static buffers are process-global and NOT protected by a mutex
// at this stage. POSIX getpwent is non-reentrant.
//
// A single static buffer and struct passwd are reused across getpwent,
// getpwnam, and getpwuid per POSIX ("The return value may point to a static
// area which is overwritten by a subsequent call to getpwent(), getpwnam(),
// or getpwuid()"), growing only to the high-water mark of the largest record
// seen. endpwent() closes the file stream without freeing the buffer so that
// pointers returned prior to endpwent() remain valid until the next
// non-reentrant call.
static LIBC_CONSTINIT DynamicBuffer line_buffer;
static LIBC_CONSTINIT struct passwd pwd_entry = {};

void TESTONLY_set_passwd_path(const char *path) {
  close();
  line_buffer.release();
  passwd_file_path = path;
  db.set_path(path);
}

void TESTONLY_reset_passwd_path() {
  close();
  line_buffer.release();
  passwd_file_path = LIBC_COPT_PWD_FILE_PATH;
  db.set_path(LIBC_COPT_PWD_FILE_PATH);
}

namespace {
nss::Cursor cursor;
} // namespace

ErrorOr<void> open() {
  nss::reset(cursor, "endpwent");
  return db.setdb();
}

ErrorOr<void> close() {
  nss::reset(cursor, "endpwent");
  return db.enddb();
}

ErrorOr<bool> read_next(struct passwd *pwd, cpp::span<char> buffer) {
  return nss::next(cursor, nss::PASSWD, "setpwent", "getpwent_r", "endpwent",
                   pwd, buffer, [&] { return db.getnext(pwd, buffer); });
}

ErrorOr<struct passwd *> read_next() {
  auto res = nss::with_growing_buffer(line_buffer, [](cpp::span<char> buffer) {
    return read_next(&pwd_entry, buffer);
  });
  if (!res.has_value())
    return Error(res.error());
  if (!res.value())
    return nullptr;
  return &pwd_entry;
}

namespace {

// The lookups are shared between the caller-supplied fixed buffer used by the
// reentrant entrypoints and the process-global growable buffer used by the
// non-reentrant ones.
template <typename BufferType>
ErrorOr<bool> lookup_by_name(cpp::string_view name, struct passwd *pwd,
                             BufferType &buffer, const char *path) {
  ScopedFlatFileDatabase<struct passwd> local_db(path);
  auto matcher = [name](const struct passwd &entry) {
    return cpp::string_view(entry.pw_name) == name;
  };
  return local_db.lookup(matcher, pwd, buffer);
}

template <typename BufferType>
ErrorOr<bool> lookup_by_uid(uid_t uid, struct passwd *pwd, BufferType &buffer,
                            const char *path) {
  ScopedFlatFileDatabase<struct passwd> local_db(path);
  auto matcher = [uid](const struct passwd &entry) {
    return entry.pw_uid == uid;
  };
  return local_db.lookup(matcher, pwd, buffer);
}

#if defined(__ANDROID__)
// An entry for a user which is in no file, with its strings in `buffer`. The
// fields bionic leaves null are null here too.
ErrorOr<bool> make_entry(cpp::string_view name, uid_t uid, cpp::string_view dir,
                         struct passwd *pwd, cpp::span<char> buffer) {
  constexpr cpp::string_view SHELL = "/bin/sh";
  if (buffer.size() < name.size() + dir.size() + SHELL.size() + 3)
    return Error(ERANGE);
  char *out = buffer.data();
  auto store = [&out](cpp::string_view text) {
    char *start = out;
    for (char c : text)
      *out++ = c;
    *out++ = '\0';
    return start;
  };
  *pwd = {};
  pwd->pw_name = store(name);
  pwd->pw_dir = store(dir);
  pwd->pw_shell = store(SHELL);
  pwd->pw_uid = uid;
  pwd->pw_gid = uid;
  return true;
}

// The first partition's passwd file with an entry `matcher` accepts.
template <typename Matcher>
ErrorOr<bool> lookup_in_partitions(Matcher matcher, struct passwd *pwd,
                                   cpp::span<char> buffer) {
  for (const android::Partition &partition : android::PARTITIONS) {
    ScopedFlatFileDatabase<struct passwd> local_db(partition.passwd);
    auto allowed = [&](const struct passwd &entry) {
      return android::is_partition_id(entry.pw_uid) &&
             cpp::string_view(entry.pw_name).starts_with(partition.prefix) &&
             matcher(entry);
    };
    auto found = local_db.lookup(allowed, pwd, buffer);
    // A partition without the file adds nothing.
    if (found.has_value() ? found.value() : found.error() == ERANGE)
      return found;
  }
  return false;
}

ErrorOr<bool> android_find_by_uid(uid_t uid, struct passwd *pwd,
                                  cpp::span<char> buffer) {
  if (const android::Id *entry = android::system_id(uid))
    return make_entry(entry->name, uid, "/", pwd, buffer);
  auto found = lookup_in_partitions(
      [uid](const struct passwd &entry) { return entry.pw_uid == uid; }, pwd,
      buffer);
  if (!found.has_value() || found.value())
    return found;
  auto name = android::made_up_name(uid, /*group=*/false);
  if (!name)
    return false;
  const bool app = !android::is_oem_id(uid) &&
                   uid % android::USER_OFFSET >= android::APP_IDS.start;
  return make_entry(name->view(), uid, app ? "/data" : "/", pwd, buffer);
}

ErrorOr<bool> android_find_by_name(cpp::string_view name, struct passwd *pwd,
                                   cpp::span<char> buffer) {
  if (const android::Id *entry = android::system_id(name))
    return make_entry(name, entry->id, "/", pwd, buffer);
  auto found = lookup_in_partitions(
      [name](const struct passwd &entry) {
        return cpp::string_view(entry.pw_name) == name;
      },
      pwd, buffer);
  if (!found.has_value() || found.value())
    return found;
  auto uid = android::made_up_id(name, /*group=*/false);
  if (!uid)
    return false;
  return android_find_by_uid(*uid, pwd, buffer);
}
#endif // __ANDROID__

} // namespace

ErrorOr<bool> find_by_name(cpp::string_view name, struct passwd *pwd,
                           cpp::span<char> buffer, const char *path) {
  if (path)
    return lookup_by_name(name, pwd, buffer, path);
#if defined(__ANDROID__)
  // A test which has named a file of its own is answered from that.
  if (cpp::string_view(passwd_file_path) == LIBC_COPT_PWD_FILE_PATH)
    return android_find_by_name(name, pwd, buffer);
#endif
  nss::CString text(name);
  if (!text.ok())
    return false;
  return nss::find(nss::PASSWD, "getpwnam_r", text.get(), pwd, buffer, [&] {
    return lookup_by_name(name, pwd, buffer, passwd_file_path);
  });
}

ErrorOr<bool> find_by_uid(uid_t uid, struct passwd *pwd, cpp::span<char> buffer,
                          const char *path) {
  if (path)
    return lookup_by_uid(uid, pwd, buffer, path);
#if defined(__ANDROID__)
  // A test which has named a file of its own is answered from that.
  if (cpp::string_view(passwd_file_path) == LIBC_COPT_PWD_FILE_PATH)
    return android_find_by_uid(uid, pwd, buffer);
#endif
  return nss::find(nss::PASSWD, "getpwuid_r", uid, pwd, buffer, [&] {
    return lookup_by_uid(uid, pwd, buffer, passwd_file_path);
  });
}

ErrorOr<struct passwd *> find_by_name(cpp::string_view name) {
  auto res = nss::with_growing_buffer(line_buffer, [&](cpp::span<char> buffer) {
    return find_by_name(name, &pwd_entry, buffer, nullptr);
  });
  if (!res.has_value())
    return Error(res.error());
  if (!res.value())
    return nullptr;
  return &pwd_entry;
}

ErrorOr<struct passwd *> find_by_uid(uid_t uid) {
  auto res = nss::with_growing_buffer(line_buffer, [&](cpp::span<char> buffer) {
    return find_by_uid(uid, &pwd_entry, buffer, nullptr);
  });
  if (!res.has_value())
    return Error(res.error());
  if (!res.value())
    return nullptr;
  return &pwd_entry;
}

} // namespace pwd
} // namespace LIBC_NAMESPACE_DECL
