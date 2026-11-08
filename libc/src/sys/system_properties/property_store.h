//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The process's view of the system properties.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_SYS_SYSTEM_PROPERTIES_PROPERTY_STORE_H
#define LLVM_LIBC_SRC_SYS_SYSTEM_PROPERTIES_PROPERTY_STORE_H

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/limits_macros.h"
#include "hdr/sys_mman_macros.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/sys_stat_macros.h"
#include "hdr/system_properties_macros.h"
#include "hdr/time_macros.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_sockaddr_un.h"
#include "hdr/types/struct_stat.h"
#include "hdr/types/struct_timespec.h"
#include "src/__support/CPP/atomic.h"
#include "src/__support/CPP/mutex.h"
#include "src/__support/CPP/optional.h"
#include "src/__support/OSUtil/linux/stat/stat_at.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/connect.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/fsetxattr.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/ftruncate.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getuid.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/munmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/read.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sendto.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/socket.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/linux/futex_utils.h"
#include "src/__support/threads/raw_mutex.h"
#include "src/__support/time/clock_gettime.h"
#include "src/stdlib/environ_internal.h"
#include "src/sys/system_properties/property_area.h"
#include "src/sys/system_properties/property_info.h"

namespace LIBC_NAMESPACE_DECL {
namespace system_properties {

constexpr char SERVICE_SOCKET[] = "/dev/socket/" PROP_SERVICE_NAME;

// Where the areas are when there is a directory of them: the file that tells
// which context a property is in, the area that holds the serial everything
// waits on, and then one area for each context, named after it.
constexpr char INFO_FILE[] = "property_info";
constexpr char SERIAL_FILE[] = "properties_serial";
constexpr char SERIAL_CONTEXT[] = "u:object_r:properties_serial:s0";
constexpr char SELINUX_XATTR[] = "security.selinux";
constexpr char APPCOMPAT_PREFIX[] = "ro.appcompat_override.";
constexpr char APPCOMPAT_ENV[] = "BIONIC_APPCOMPAT_OVERRIDE";

// Whether a property reads from its ro.appcompat_override. twin first, which
// the zygote turns on for the apps it starts.
enum class AppcompatOverride : uint32_t { UNKNOWN, OFF, ON };

struct State {
  // The only area, or the one with the serial when there is a directory. The
  // members up to |contexts| are set before it is, and do not change after.
  cpp::Atomic<Area *> area = nullptr;
  bool writable = false;
  bool custom_filename = false;
  bool directory = false;
  PropertyInfo info;
  // One for each context the info file names, of which there is no fixed
  // number: an Android build today has several hundred.
  cpp::Atomic<Area *> *contexts = nullptr;
  cpp::Atomic<AppcompatOverride> appcompat_override =
      AppcompatOverride::UNKNOWN;
  // Held while the area is mapped or created.
  RawMutex lock;
  char filename[PATH_MAX] = {};
};

LIBC_INLINE State &state() {
  static State instance;
  return instance;
}

LIBC_INLINE const char *filename() {
  State &s = state();
  return s.custom_filename ? s.filename : PROP_DIRNAME;
}

LIBC_INLINE bool set_filename(const char *path) {
  State &s = state();
  const size_t length = internal::string_length(path);
  if (length >= sizeof(s.filename))
    return false;
  inline_memcpy(s.filename, path, length + 1);
  s.custom_filename = true;
  return true;
}

LIBC_INLINE bool is_read_only(const char *name) {
  return name[0] == 'r' && name[1] == 'o' && name[2] == '.';
}

LIBC_INLINE bool join(char *out, const char *directory, const char *leaf) {
  const size_t directory_length = internal::string_length(directory);
  const size_t leaf_length = internal::string_length(leaf);
  if (directory_length + 1 + leaf_length >= PATH_MAX)
    return false;
  inline_memcpy(out, directory, directory_length);
  out[directory_length] = '/';
  inline_memcpy(out + directory_length + 1, leaf, leaf_length + 1);
  return true;
}

LIBC_INLINE bool is_directory(const char *path) {
  struct stat info = {};
  auto status = internal::stat_at(AT_FDCWD, path, 0, &info);
  return status && S_ISDIR(info.st_mode);
}

// Creates a file for an area and maps it to write, which only the process that
// serves the properties does. It is made once: a file that is already there is
// somebody else's. The label is what lets the programs that may read it do so;
// where there is no SELinux to give one, the file is left as it is.
LIBC_INLINE ErrorOr<Area *> create_file(const char *path, const char *label) {
  auto fd = linux_syscalls::open(
      path, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_EXCL, 0444);
  if (!fd) {
    return Error(fd.error());
  }
  if (label != nullptr)
    (void)linux_syscalls::fsetxattr(fd.value(), SELINUX_XATTR, label,
                                    internal::string_length(label) + 1, 0);
  auto sized = linux_syscalls::ftruncate(fd.value(), AREA_SIZE);
  if (!sized) {
    (void)linux_syscalls::close(fd.value());
    return Error(sized.error());
  }
  auto mapped = linux_syscalls::mmap(nullptr, AREA_SIZE, PROT_READ | PROT_WRITE,
                                     MAP_SHARED, fd.value(), 0);
  (void)linux_syscalls::close(fd.value());
  if (!mapped) {
    return Error(mapped.error());
  }
  Area *area = static_cast<Area *>(mapped.value());
  area->init();
  return area;
}

// Maps a file to read. Anything another user could have written to is not
// trusted, as a program decides what to do by what it says. Gives the size of
// what was mapped, which is all of the file unless it is an area.
LIBC_INLINE ErrorOr<void *> map_trusted(const char *path, size_t minimum,
                                        bool whole, size_t *mapped_size) {
  auto fd = linux_syscalls::open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC, 0);
  if (!fd) {
    return Error(fd.error());
  }
  struct stat info = {};
  auto status = internal::stat_at(fd.value(), "", AT_EMPTY_PATH, &info);
  if (!status) {
    (void)linux_syscalls::close(fd.value());
    return Error(status.error());
  }
  const bool trusted =
      (info.st_uid == 0 || info.st_uid == linux_syscalls::getuid()) &&
      (info.st_mode & (S_IWGRP | S_IWOTH)) == 0 &&
      static_cast<size_t>(info.st_size) >= minimum;
  if (!trusted) {
    (void)linux_syscalls::close(fd.value());
    return Error(EPERM);
  }
  const size_t length = whole ? static_cast<size_t>(info.st_size) : minimum;
  auto mapped = linux_syscalls::mmap(nullptr, length, PROT_READ, MAP_SHARED,
                                     fd.value(), 0);
  (void)linux_syscalls::close(fd.value());
  if (!mapped) {
    return Error(mapped.error());
  }
  if (mapped_size != nullptr)
    *mapped_size = length;
  return mapped.value();
}

LIBC_INLINE ErrorOr<Area *> map_area_file(const char *path) {
  auto mapped = map_trusted(path, AREA_SIZE, false, nullptr);
  if (!mapped)
    return Error(mapped.error());
  Area *area = static_cast<Area *>(*mapped);
  if (!area->valid()) {
    (void)linux_syscalls::munmap(area, AREA_SIZE);
    return Error(EINVAL);
  }
  return area;
}

namespace {

// What the info file of a directory says, and room for the areas it names.
struct Directory {
  PropertyInfo info;
  void *data = nullptr;
  size_t size = 0;
  cpp::Atomic<Area *> *contexts = nullptr;
  size_t contexts_size = 0;
};

} // anonymous namespace

LIBC_INLINE void unmap_info(Directory &directory) {
  if (directory.contexts != nullptr)
    (void)linux_syscalls::munmap(directory.contexts, directory.contexts_size);
  if (directory.data != nullptr)
    (void)linux_syscalls::munmap(directory.data, directory.size);
}

// Reads the file that says where each property goes.
LIBC_INLINE ErrorOr<int> map_info(const char *path_of_directory,
                                  Directory &directory) {
  char path[PATH_MAX];
  if (!join(path, path_of_directory, INFO_FILE)) {
    return Error(ENAMETOOLONG);
  }
  auto data = map_trusted(path, sizeof(uint32_t), true, &directory.size);
  if (!data)
    return Error(data.error());
  directory.data = *data;
  directory.info = PropertyInfo(directory.data, directory.size);
  if (!directory.info.valid()) {
    unmap_info(directory);
    return Error(EINVAL);
  }
  directory.contexts_size =
      (static_cast<size_t>(directory.info.num_contexts()) + 1) *
      sizeof(cpp::Atomic<Area *>);
  auto table = linux_syscalls::mmap(nullptr, directory.contexts_size,
                                    PROT_READ | PROT_WRITE,
                                    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (!table.has_value()) {
    unmap_info(directory);
    return Error(table.error());
  }
  directory.contexts = static_cast<cpp::Atomic<Area *> *>(table.value());
  return 0;
}

// Makes a directory of areas the one in use. The area goes last, as that is
// what the other threads look at.
LIBC_INLINE void publish(const Directory &directory, Area *serial_area,
                         bool writable) {
  State &s = state();
  s.info = directory.info;
  s.contexts = directory.contexts;
  s.directory = true;
  s.writable = writable;
  s.area.store(serial_area, cpp::MemoryOrder::RELEASE);
}

LIBC_INLINE void publish(Area *area, bool writable) {
  State &s = state();
  s.writable = writable;
  s.area.store(area, cpp::MemoryOrder::RELEASE);
}

// Creates the area of every context the info file names.
LIBC_INLINE ErrorOr<int> create_contexts(const Directory &directory) {
  const uint32_t count = directory.info.num_contexts();
  for (uint32_t i = 0; i < count; ++i) {
    char path[PATH_MAX];
    const char *context = directory.info.context(i);
    if (context == nullptr || !join(path, filename(), context)) {
      return Error(EINVAL);
    }
    auto area = create_file(path, context);
    if (!area)
      return Error(area.error());
    directory.contexts[i].store(*area, cpp::MemoryOrder::RELAXED);
  }
  return 0;
}

// Creates the areas of a directory. The files made before a failure stay, but
// nothing of them is mapped.
LIBC_INLINE ErrorOr<int> create_directory() {
  Directory directory;
  if (auto mapped = map_info(filename(), directory); !mapped)
    return mapped;
  char path[PATH_MAX];
  ErrorOr<Area *> serial_area = Error(ENAMETOOLONG);
  if (join(path, filename(), SERIAL_FILE))
    serial_area = create_file(path, SERIAL_CONTEXT);
  ErrorOr<int> result = serial_area ? create_contexts(directory)
                                    : ErrorOr<int>(Error(serial_area.error()));
  if (result) {
    publish(directory, *serial_area, /*writable=*/true);
    return 0;
  }
  if (serial_area)
    (void)linux_syscalls::munmap(*serial_area, AREA_SIZE);
  const uint32_t count = directory.info.num_contexts();
  for (uint32_t i = 0; i < count; ++i)
    if (Area *area = directory.contexts[i].load(cpp::MemoryOrder::RELAXED))
      (void)linux_syscalls::munmap(area, AREA_SIZE);
  unmap_info(directory);
  return result;
}

// Creates the area, or the directory of them.
LIBC_INLINE ErrorOr<int> create_area() {
  cpp::lock_guard guard(state().lock);
  if (is_directory(filename()))
    return create_directory();
  auto area = create_file(filename(), nullptr);
  if (!area)
    return Error(area.error());
  publish(*area, /*writable=*/true);
  return 0;
}

LIBC_INLINE ErrorOr<int> map_directory() {
  Directory directory;
  if (auto mapped = map_info(filename(), directory); !mapped)
    return mapped;
  char path[PATH_MAX];
  ErrorOr<Area *> serial_area = Error(ENAMETOOLONG);
  if (join(path, filename(), SERIAL_FILE))
    serial_area = map_area_file(path);
  if (!serial_area) {
    unmap_info(directory);
    return Error(serial_area.error());
  }
  publish(directory, *serial_area, /*writable=*/false);
  return 0;
}

// Maps the area, or the directory of them, to read.
LIBC_INLINE ErrorOr<int> map_area() {
  if (is_directory(filename()))
    return map_directory();
  auto area = map_area_file(filename());
  if (!area)
    return Error(area.error());
  publish(*area, /*writable=*/false);
  return 0;
}

// The area is mapped the first time something needs it. With a directory of
// them this is the one that holds the serial of all of them.
LIBC_INLINE ErrorOr<Area *> area() {
  State &s = state();
  if (Area *mapped = s.area.load(cpp::MemoryOrder::ACQUIRE))
    return mapped;
  cpp::lock_guard guard(s.lock);
  if (s.area.load(cpp::MemoryOrder::RELAXED) == nullptr)
    if (auto mapped = map_area(); !mapped)
      return Error(mapped.error());
  return s.area.load(cpp::MemoryOrder::RELAXED);
}

// The area of a context, which is mapped the first time it is needed.
LIBC_INLINE Area *context_area(uint32_t index) {
  State &s = state();
  cpp::Atomic<Area *> &slot = s.contexts[index];
  if (Area *mapped = slot.load(cpp::MemoryOrder::ACQUIRE))
    return mapped;
  char path[PATH_MAX];
  const char *context = s.info.context(index);
  if (context == nullptr || !join(path, filename(), context))
    return nullptr;
  auto file = map_area_file(path);
  if (!file)
    return nullptr;
  Area *mapped = *file;
  Area *other = nullptr;
  if (slot.compare_exchange_strong(other, mapped, cpp::MemoryOrder::ACQ_REL,
                                   cpp::MemoryOrder::ACQUIRE))
    return mapped;
  // Another thread was faster, and its mapping may already be in use.
  (void)linux_syscalls::munmap(mapped, AREA_SIZE);
  return other;
}

// The name with the override prefix in front of it, if that fits.
LIBC_INLINE bool join_name(char *out, size_t size, const char *name) {
  const size_t prefix = sizeof(APPCOMPAT_PREFIX) - 1;
  const size_t length = internal::string_length(name);
  if (prefix + length + 1 > size)
    return false;
  inline_memcpy(out, APPCOMPAT_PREFIX, prefix);
  inline_memcpy(out + prefix, name, length + 1);
  return true;
}

// The area that a property is kept in.
LIBC_INLINE Area *area_for(const char *name) {
  State &s = state();
  auto only = area();
  if (!only)
    return nullptr;
  if (!s.directory)
    return *only;
  const uint32_t index = s.info.context_of(name);
  if (index == NO_INDEX || index >= s.info.num_contexts())
    return nullptr;
  return context_area(index);
}

// The property of the name, or the override of it when the overrides are on
// and there is one.
LIBC_INLINE const PropInfo *find_property(const char *name) {
  State &s = state();
  AppcompatOverride override =
      s.appcompat_override.load(cpp::MemoryOrder::RELAXED);
  if (override == AppcompatOverride::UNKNOWN) {
    const AppcompatOverride asked =
        internal::EnvironmentManager::get_instance().get(APPCOMPAT_ENV) !=
                nullptr
            ? AppcompatOverride::ON
            : AppcompatOverride::OFF;
    // The zygote may have turned it on in the meantime, which stands.
    if (s.appcompat_override.compare_exchange_strong(override, asked,
                                                     cpp::MemoryOrder::RELAXED,
                                                     cpp::MemoryOrder::RELAXED))
      override = asked;
  }
  if (override == AppcompatOverride::ON) {
    char overridden[PATH_MAX];
    if (join_name(overridden, sizeof(overridden), name)) {
      Area *a = area_for(overridden);
      const PropInfo *found = a == nullptr ? nullptr : a->find(overridden);
      if (found != nullptr)
        return found;
    }
  }
  Area *a = area_for(name);
  return a == nullptr ? nullptr : a->find(name);
}

// Calls the function with every area there is. An area that cannot be mapped,
// as the programs that read this may not be allowed to, is left out.
template <typename Function> LIBC_INLINE bool for_each_area(Function function) {
  State &s = state();
  auto only = area();
  if (!only)
    return false;
  if (!s.directory) {
    function(*only);
    return true;
  }
  const uint32_t count = s.info.num_contexts();
  for (uint32_t i = 0; i < count; ++i) {
    if (Area *mapped = context_area(i))
      function(mapped);
  }
  return true;
}

LIBC_INLINE void wake(Word &word) {
  (void)reinterpret_cast<Futex *>(&word)->notify_all(/*is_shared=*/true);
}

// Says that something in one of the areas changed.
LIBC_INLINE void bump_serial(Area *serial_area) {
  Word &serial = serial_area->serial();
  serial.store(serial.load(cpp::MemoryOrder::RELAXED) + 1,
               cpp::MemoryOrder::RELEASE);
  wake(serial);
}

// Copies the value out, from the backup when it is being changed as it is read.
// The length is checked against the serial before and after, as that is how a
// change in between shows.
LIBC_INLINE uint32_t read_value(const PropInfo *info, char *value) {
  Word &word = const_cast<Word &>(info->serial);
  uint32_t serial = word.load(cpp::MemoryOrder::ACQUIRE);
  for (;;) {
    const uint32_t length = serial_value_length(serial);
    const char *source = serial_dirty(serial)
                             ? area_for(info->name())->dirty_backup_area()
                             : info->value;
    inline_memcpy(value, source, length + 1);
    cpp::atomic_thread_fence(cpp::MemoryOrder::ACQUIRE);
    const uint32_t again = word.load(cpp::MemoryOrder::RELAXED);
    if (again == serial)
      return length;
    serial = again;
  }
}

LIBC_INLINE ErrorOr<int> add(const char *name, uint32_t name_length,
                             const char *value, uint32_t value_length) {
  if (name_length < 1) {
    return Error(EINVAL);
  }
  if (value_length >= VALUE_MAX && !is_read_only(name)) {
    return Error(EINVAL);
  }
  State &s = state();
  Area *serial_area = s.area.load(cpp::MemoryOrder::ACQUIRE);
  if (serial_area == nullptr || !s.writable) {
    return Error(EPERM);
  }
  Area *target = area_for(name);
  if (target == nullptr)
    return Error(ENOENT);
  if (target->find(name) != nullptr) {
    return Error(EEXIST);
  }
  if (!target->add(name, name_length, value, value_length)) {
    return Error(ENOSPC);
  }
  bump_serial(serial_area);
  return 0;
}

LIBC_INLINE ErrorOr<int> update(PropInfo *info, const char *value,
                                uint32_t length) {
  State &s = state();
  Area *serial_area = s.area.load(cpp::MemoryOrder::ACQUIRE);
  if (serial_area == nullptr || !s.writable) {
    return Error(EPERM);
  }
  if (length >= VALUE_MAX || info->is_long()) {
    return Error(EINVAL);
  }
  uint32_t serial = info->serial.load(cpp::MemoryOrder::RELAXED);
  // Readers that arrive while the value is being written take the old one
  // from here.
  Area *holder = area_for(info->name());
  if (holder == nullptr)
    return Error(ENOENT);
  inline_memcpy(holder->dirty_backup_area(), info->value,
                serial_value_length(serial) + 1);
  cpp::atomic_thread_fence(cpp::MemoryOrder::RELEASE);
  serial |= 1;
  info->serial.store(serial, cpp::MemoryOrder::RELAXED);
  inline_memcpy(info->value, value, length);
  info->value[length] = '\0';
  info->serial.store((length << 24) | ((serial + 1) & 0xffffff),
                     cpp::MemoryOrder::RELEASE);
  wake(info->serial);
  bump_serial(serial_area);
  return 0;
}

// Waits for the serial of a property, or of the whole area when there is no
// property, to move on from the one given.
LIBC_INLINE bool wait(const PropInfo *info, uint32_t old_serial,
                      uint32_t *new_serial, const timespec *relative) {
  auto a = area();
  if (!a)
    return false;
  Word &word =
      info != nullptr ? const_cast<Word &>(info->serial) : (*a)->serial();
  cpp::optional<Futex::Timeout> timeout = cpp::nullopt;
  if (relative != nullptr) {
    timespec now = {};
    if (!internal::clock_gettime(CLOCK_MONOTONIC, &now))
      return false;
    timespec deadline = {now.tv_sec + relative->tv_sec,
                         now.tv_nsec + relative->tv_nsec};
    if (deadline.tv_nsec >= 1000000000) {
      deadline.tv_nsec -= 1000000000;
      ++deadline.tv_sec;
    }
    auto converted = Futex::Timeout::from_timespec(deadline, false);
    if (!converted)
      return false;
    timeout = cpp::optional<Futex::Timeout>(converted.value());
  }
  Futex *futex = reinterpret_cast<Futex *>(&word);
  for (;;) {
    const uint32_t current = word.load(cpp::MemoryOrder::ACQUIRE);
    // Only the serial of a property has a bit that says it is being changed.
    // That of the area is a count.
    if (current != old_serial && (info == nullptr || !serial_dirty(current))) {
      if (new_serial != nullptr)
        *new_serial = current;
      return true;
    }
    auto result = futex->wait(current, timeout, /*is_shared=*/true);
    if (!result && result.error() == ETIMEDOUT)
      return false;
  }
}

// Sends all of it, with an error rather than a signal if init has gone.
LIBC_INLINE bool send_all(int fd, const void *data, size_t size) {
  const char *bytes = static_cast<const char *>(data);
  while (size > 0) {
    auto sent =
        linux_syscalls::sendto(fd, bytes, size, MSG_NOSIGNAL, nullptr, 0);
    if (!sent && sent.error() == EINTR)
      continue;
    if (!sent || sent.value() <= 0)
      return false;
    bytes += sent.value();
    size -= static_cast<size_t>(sent.value());
  }
  return true;
}

LIBC_INLINE bool read_all(int fd, void *data, size_t size) {
  char *bytes = static_cast<char *>(data);
  while (size > 0) {
    auto received = linux_syscalls::read(fd, bytes, size);
    if (!received) {
      if (received.error() == EINTR)
        continue;
      return false;
    }
    if (received.value() <= 0)
      return false;
    bytes += received.value();
    size -= static_cast<size_t>(received.value());
  }
  return true;
}

// Asks the process that serves the properties to set one, as only it may.
LIBC_INLINE ErrorOr<int> set(const char *name, const char *value) {
  if (name == nullptr) {
    return Error(EINVAL);
  }
  if (value == nullptr)
    value = "";
  const size_t name_length = internal::string_length(name);
  const size_t value_length = internal::string_length(value);
  // MSG_SETPROP2 carries the name's length, so a name has no upper bound here,
  // as in Bionic.
  if (name_length < 1 || (value_length >= VALUE_MAX && !is_read_only(name))) {
    return Error(EINVAL);
  }
  auto fd = linux_syscalls::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (!fd) {
    return Error(fd.error());
  }
  struct sockaddr_un address = {};
  address.sun_family = AF_UNIX;
  inline_memcpy(address.sun_path, SERVICE_SOCKET, sizeof(SERVICE_SOCKET));
  auto connected = linux_syscalls::connect(
      fd.value(), reinterpret_cast<struct sockaddr *>(&address),
      sizeof(address));
  if (!connected) {
    (void)linux_syscalls::close(fd.value());
    return Error(connected.error());
  }
  const uint32_t command = PROP_MSG_SETPROP2;
  const uint32_t name_size = static_cast<uint32_t>(name_length);
  const uint32_t value_size = static_cast<uint32_t>(value_length);
  int32_t reply = -1;
  const bool sent = send_all(fd.value(), &command, sizeof(command)) &&
                    send_all(fd.value(), &name_size, sizeof(name_size)) &&
                    send_all(fd.value(), name, name_length) &&
                    send_all(fd.value(), &value_size, sizeof(value_size)) &&
                    send_all(fd.value(), value, value_length);
  // Like Bionic, wait for the answer however long init takes: it is
  // single-threaded and slow while it starts services, and a caller that gave
  // up early would see a set that still happens.
  const bool answered = sent && read_all(fd.value(), &reply, sizeof(reply));
  (void)linux_syscalls::close(fd.value());
  if (!answered) {
    return Error(EIO);
  }
  if (reply != 0)
    return Error(EPERM); // It refused.
  return 0;
}

} // namespace system_properties
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_SYS_SYSTEM_PROPERTIES_PROPERTY_STORE_H
