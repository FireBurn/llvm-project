//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The walk of a directory tree behind ftw and nftw
///
//===----------------------------------------------------------------------===//

#include "src/ftw/ftw_walk.h"

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/ftw_macros.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/func/realloc.h"
#include "hdr/limits_macros.h"
#include "hdr/sys_stat_macros.h"
#include "hdr/types/dev_t.h"
#include "hdr/types/off_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/struct_FTW.h"
#include "hdr/types/struct_dirent.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/File/dir.h"
#include "src/__support/OSUtil/linux/stat/stat_at.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/chdir.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/fchdir.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {
namespace ftw_internal {

// How far down the walk may go. Each level adds at least two characters to
// the path, so nothing deeper than this can be named.
constexpr int MAX_DEPTH = PATH_MAX / 2;

// What visiting one entry led to.
enum class Step {
  Continue,     // Carry on with the next entry.
  SkipSiblings, // Leave the rest of the directory this entry is in.
  Stop          // The callback ended the walk; its value is in the state.
};

// The path being walked, built up in place so each level appends its own
// component rather than the whole path being formed again.
class PathBuffer {
public:
  LIBC_INLINE bool set(const char *path) {
    length_ = internal::string_length(path);
    if (length_ >= sizeof(buffer_))
      return false;
    inline_memcpy(buffer_, path, length_ + 1);
    // A trailing separator would give every component below it an empty one
    // to follow, so it goes, except from the root which is only that.
    while (length_ > 1 && buffer_[length_ - 1] == '/')
      buffer_[--length_] = '\0';
    return true;
  }

  // Appends a component and reports where its name begins, which is the base
  // offset the callback is given. The walk is recursive, so what to go back
  // to is the caller's to hold rather than this object's.
  LIBC_INLINE bool push(const char *name, size_t &base) {
    const size_t name_length = internal::string_length(name);
    const bool separator = length_ != 0 && buffer_[length_ - 1] != '/';
    if (length_ + name_length + (separator ? 1 : 0) >= sizeof(buffer_))
      return false;
    if (separator)
      buffer_[length_++] = '/';
    base = length_;
    inline_memcpy(buffer_ + length_, name, name_length + 1);
    length_ += name_length;
    return true;
  }

  LIBC_INLINE size_t length() const { return length_; }

  LIBC_INLINE void truncate(size_t length) {
    length_ = length;
    buffer_[length_] = '\0';
  }

  LIBC_INLINE const char *get() const { return buffer_; }

  // Calls `use` with the directory the entry named from `base` is in.
  template <typename F> LIBC_INLINE auto with_parent(size_t base, F use) {
    const char kept = buffer_[base];
    buffer_[base] = '\0';
    auto result = use(base == 0 ? "." : buffer_);
    buffer_[base] = kept;
    return result;
  }

  // Where the last component of the path starts.
  LIBC_INLINE size_t base() const {
    size_t last = 0;
    for (size_t i = 0; i < length_; ++i)
      if (buffer_[i] == '/')
        last = i + 1;
    return last;
  }

private:
  char buffer_[PATH_MAX] = {};
  size_t length_ = 0;
};

// The directories a walk has already been through, kept only when symbolic
// links are followed. Without this a link back up the tree would send the
// walk round for ever.
class VisitedSet {
public:
  LIBC_INLINE ~VisitedSet() { ::free(entries_); }

  // True if this directory has been through the walk already.
  LIBC_INLINE bool seen(const struct stat &info) const {
    for (size_t i = 0; i < count_; ++i)
      if (entries_[i].device == info.st_dev && entries_[i].inode == info.st_ino)
        return true;
    return false;
  }

  LIBC_INLINE bool remember(const struct stat &info) {
    if (count_ == capacity_) {
      const size_t next = capacity_ == 0 ? 16 : capacity_ * 2;
      void *grown = ::realloc(entries_, next * sizeof(Entry));
      if (grown == nullptr)
        return false;
      entries_ = static_cast<Entry *>(grown);
      capacity_ = next;
    }
    entries_[count_].device = info.st_dev;
    entries_[count_].inode = info.st_ino;
    ++count_;
    return true;
  }

private:
  struct Entry {
    dev_t device;
    ino_t inode;
  };
  Entry *entries_ = nullptr;
  size_t count_ = 0;
  size_t capacity_ = 0;
};

struct Walk {
  Callback callback;
  int flags = 0;
  bool action_return_values = false;
  // How many directories may be open at once, which the caller sets.
  int descriptors = 1;
  // Under FTW_CHDIR, the directory the walk was started from, which is what the
  // paths are relative to.
  int start_directory = -1;
  // The device the walk started on, so FTW_MOUNT can tell where it ends.
  dev_t root_device = 0;
  // What the callback returned when it ended the walk, which is what the
  // caller is told.
  int stop_value = 0;
  // Only used when links are followed, which is the only way round a cycle.
  VisitedSet visited;
};

// Turns what the callback returned into what to do next. Without
// FTW_ACTIONRETVAL any non zero value ends the walk; with it the value says
// which of the four things to do.
static Step act_on(Walk &walk, int result, bool &skip_subtree) {
  skip_subtree = false;
  if (!walk.action_return_values) {
    if (result == 0)
      return Step::Continue;
    walk.stop_value = result;
    return Step::Stop;
  }
  switch (result) {
  case FTW_CONTINUE:
    return Step::Continue;
  case FTW_SKIP_SUBTREE:
    skip_subtree = true;
    return Step::Continue;
  case FTW_SKIP_SIBLINGS:
    return Step::SkipSiblings;
  default:
    walk.stop_value = FTW_STOP;
    return Step::Stop;
  }
}

static ErrorOr<void> stat_path(const char *path, struct stat *info, int flags) {
  return internal::stat_at(AT_FDCWD, path, flags, info);
}

// Makes a directory of the walk the current one if FTW_CHDIR asked for that.
static ErrorOr<void> enter(const Walk &walk, const char *directory) {
  if (walk.start_directory < 0)
    return {};
  ErrorOr<int> result = linux_syscalls::fchdir(walk.start_directory);
  if (result)
    result = linux_syscalls::chdir(directory);
  if (!result)
    return Error(result.error());
  return {};
}

// The name to reach an entry by from the current directory, which under
// FTW_CHDIR is the one the entry is in. The root directory has no other name.
static const char *access_name(const Walk &walk, const PathBuffer &path,
                               size_t base) {
  return walk.start_directory < 0 || path.get()[base] == '\0'
             ? path.get()
             : path.get() + base;
}

static bool is_dot_or_dot_dot(const char *name) {
  return name[0] == '.' &&
         (name[1] == '\0' || (name[1] == '.' && name[2] == '\0'));
}

static ErrorOr<Step> visit(Walk &walk, PathBuffer &path, int level,
                           size_t base);

// Reports every entry of an open directory, and closes it. The handle is
// closed before descending as well when the caller's limit on how many may be
// open at once has been reached, and reopened where it left off afterwards.
static ErrorOr<Step> walk_entries(Walk &walk, PathBuffer &path, Dir *dir,
                                  int level) {
  const bool keep_open = level + 1 < walk.descriptors;
  for (;;) {
    const ErrorOr<struct ::dirent *> next = dir->read();
    if (!next) {
      dir->close();
      return Error(next.error());
    }
    struct ::dirent *entry = *next;
    if (entry == nullptr) {
      dir->close();
      return Step::Continue;
    }
    if (is_dot_or_dot_dot(entry->d_name))
      continue;

    if (auto entered = enter(walk, path.get()); !entered) {
      dir->close();
      return Error(entered.error());
    }

    const size_t here = path.length();
    size_t child_base = 0;
    if (!path.push(entry->d_name, child_base)) {
      dir->close();
      return Error(ENAMETOOLONG);
    }

    off_t position = 0;
    if (!keep_open) {
      position = static_cast<off_t>(dir->tell());
      dir->close();
      dir = nullptr;
    }

    const ErrorOr<Step> step = visit(walk, path, level + 1, child_base);
    path.truncate(here);

    if (!step || *step == Step::Stop) {
      if (dir != nullptr)
        dir->close();
      return step;
    }

    if (!keep_open) {
      if (auto entered = enter(walk, path.get()); !entered)
        return Error(entered.error());
      auto reopened = Dir::open(walk.start_directory < 0 ? path.get() : ".");
      if (!reopened)
        return Error(reopened.error());
      dir = *reopened;
      dir->seek(position);
    }

    if (*step == Step::SkipSiblings) {
      dir->close();
      return Step::Continue;
    }
  }
}

// Reports one entry and, where it is a directory the walk should enter, what
// is below it.
static ErrorOr<Step> visit(Walk &walk, PathBuffer &path, int level,
                           size_t base) {
  struct stat info = {};
  int kind = FTW_F;
  bool is_directory = false;

  // Under FTW_PHYS a link is reported as a link. Otherwise it is followed,
  // and one whose target does not exist is reported as such.
  const bool physical = (walk.flags & FTW_PHYS) != 0;
  const char *const name = access_name(walk, path, base);
  if (!stat_path(name, &info, physical ? AT_SYMLINK_NOFOLLOW : 0)) {
    struct stat link_info = {};
    if (!physical && stat_path(name, &link_info, AT_SYMLINK_NOFOLLOW) &&
        S_ISLNK(link_info.st_mode)) {
      // A link with no target. Only nftw has a value that says so; to ftw it
      // is just something that could not be stat'd.
      kind = walk.callback.with_position != nullptr ? FTW_SLN : FTW_NS;
      info = link_info;
    } else {
      kind = FTW_NS;
    }
  } else if (S_ISDIR(info.st_mode)) {
    kind = FTW_D;
    is_directory = true;
  } else if (physical && S_ISLNK(info.st_mode)) {
    kind = FTW_SL;
  }

  // A directory on another file system is reported but not entered.
  if (is_directory && (walk.flags & FTW_MOUNT) != 0 &&
      info.st_dev != walk.root_device)
    is_directory = false;

  // Where links are followed, a directory reached a second time is passed
  // over rather than reported again, which is what keeps a link back up the
  // tree from sending the walk round for ever.
  if (is_directory && (walk.flags & FTW_PHYS) == 0) {
    if (walk.visited.seen(info))
      return Step::Continue;
    if (!walk.visited.remember(info))
      return Error(ENOMEM);
  }

  if (is_directory && level + 1 >= MAX_DEPTH)
    return Error(ELOOP);

  struct FTW position = {static_cast<int>(base), level};

  Dir *dir = nullptr;
  if (is_directory) {
    if (auto opened = Dir::open(name)) {
      dir = *opened;
    } else {
      // A directory that cannot be read is reported as unreadable, which is
      // what tells the caller nothing below it was seen.
      kind = FTW_DNR;
      is_directory = false;
    }
  }

  // FTW_DEPTH asks for a directory after its contents rather than before.
  const bool report_first = !is_directory || (walk.flags & FTW_DEPTH) == 0;

  if (report_first) {
    bool skip_subtree = false;
    const Step step = act_on(
        walk, walk.callback(path.get(), &info, kind, &position), skip_subtree);
    if (step != Step::Continue || skip_subtree) {
      if (dir != nullptr)
        dir->close();
      return skip_subtree && step == Step::Continue ? Step::Continue : step;
    }
  }

  if (!is_directory)
    return Step::Continue;

  const ErrorOr<Step> step = walk_entries(walk, path, dir, level);
  if (!step || *step != Step::Continue)
    return step;

  if (report_first)
    return Step::Continue;

  const ErrorOr<void> entered = path.with_parent(
      base, [&](const char *parent) { return enter(walk, parent); });
  if (!entered)
    return Error(entered.error());

  bool skip_subtree = false;
  return act_on(walk, walk.callback(path.get(), &info, FTW_DP, &position),
                skip_subtree);
}

ErrorOr<int> walk_tree(const char *root, Callback callback, int descriptors,
                       int flags) {
  if (root == nullptr || descriptors <= 0)
    return Error(EINVAL);

  PathBuffer path;
  if (!path.set(root))
    return Error(ENAMETOOLONG);

  Walk walk;
  walk.callback = callback;
  walk.flags = flags;
  walk.action_return_values = (flags & FTW_ACTIONRETVAL) != 0;
  walk.descriptors = descriptors;

  // A root that is not there at all is an error rather than an entry that
  // could not be stat'd: the caller named something to walk and there is
  // nothing to walk. One that exists but cannot be read still gets reported,
  // as does a symbolic link with no target.
  struct stat root_info = {};
  const bool physical = (flags & FTW_PHYS) != 0;
  const ErrorOr<void> found =
      stat_path(path.get(), &root_info, physical ? AT_SYMLINK_NOFOLLOW : 0);
  if (!found && found.error() != EACCES &&
      (physical || !stat_path(path.get(), &root_info, AT_SYMLINK_NOFOLLOW)))
    return Error(found.error());

  if ((flags & FTW_MOUNT) != 0)
    walk.root_device = root_info.st_dev;

  const size_t base = path.base();
  if ((flags & FTW_CHDIR) != 0) {
    const ErrorOr<int> start =
        linux_syscalls::open(".", O_PATH | O_DIRECTORY | O_CLOEXEC, 0);
    if (!start)
      return Error(start.error());
    walk.start_directory = *start;
  }

  const ErrorOr<void> entered = path.with_parent(
      base, [&](const char *parent) { return enter(walk, parent); });
  const ErrorOr<Step> step =
      entered ? visit(walk, path, 0, base) : Error(entered.error());
  if (walk.start_directory >= 0) {
    (void)linux_syscalls::fchdir(walk.start_directory);
    linux_syscalls::close(walk.start_directory);
  }
  if (!step)
    return Error(step.error());
  // A callback that ended the walk has its own value reported.
  return *step == Step::Stop ? walk.stop_value : 0;
}

} // namespace ftw_internal
} // namespace LIBC_NAMESPACE_DECL
