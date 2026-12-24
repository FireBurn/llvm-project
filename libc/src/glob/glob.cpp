//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of glob.
///
//===----------------------------------------------------------------------===//

#include "src/glob/glob.h"

#include "hdr/dirent_macros.h"
#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/fnmatch_macros.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/func/realloc.h"
#include "hdr/glob_macros.h"
#include "hdr/limits_macros.h"
#include "hdr/sys_stat_macros.h"
#include "hdr/types/glob_t.h"
#include "hdr/types/struct_dirent.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/File/dir.h"
#include "src/__support/OSUtil/linux/stat/stat_at.h"
#include "src/__support/common.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/error_or.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/math_extras.h"
#include "src/fnmatch/fnmatch_matcher.h"
#include "src/pwd/home_directory.h"
#include "src/stdlib/qsort_util.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

using string_view = cpp::string_view;

namespace {

// A growing vector of owned strings. glob hands the whole thing to the
// caller, so it is built with malloc rather than the internal allocator.
class PathList {
  char **items = nullptr;
  size_t count = 0;
  size_t capacity = 0;

public:
  size_t size() const { return count; }
  char **data() const { return items; }
  char *at(size_t i) const { return items[i]; }

  // Takes ownership of |path| on success. Returns false only when out of
  // memory, in which case the caller still owns |path|.
  bool append(char *path) {
    if (count == capacity) {
      size_t next = capacity == 0 ? 16 : capacity * 2;
      void *grown = ::realloc(items, next * sizeof(char *));
      if (grown == nullptr)
        return false;
      items = reinterpret_cast<char **>(grown);
      capacity = next;
    }
    items[count++] = path;
    return true;
  }

  void release() {
    items = nullptr;
    count = 0;
    capacity = 0;
  }

  void clear() {
    for (size_t i = 0; i < count; ++i)
      ::free(items[i]);
    ::free(items);
    release();
  }
};

} // namespace

static char *duplicate(string_view s, char extra = '\0') {
  size_t extra_len = extra == '\0' ? 0 : 1;
  char *out = reinterpret_cast<char *>(::malloc(s.size() + extra_len + 1));
  if (out == nullptr)
    return nullptr;
  for (size_t i = 0; i < s.size(); ++i)
    out[i] = s[i];
  if (extra_len != 0)
    out[s.size()] = extra;
  out[s.size() + extra_len] = '\0';
  return out;
}

namespace {

// Where the search reads from. GLOB_ALTDIRFUNC says the caller has put its
// own calls in the glob_t, and everything the walk does goes through these
// so there is only one place which decides.
struct DirSource {
  const glob_t *hooks; // Null unless GLOB_ALTDIRFUNC was given.

  ErrorOr<void *> opendir(const char *path) const {
    if (hooks != nullptr) {
      // The caller's function reports its error in errno.
      libc_errno = 0;
      if (void *dir = hooks->gl_opendir(path))
        return dir;
      return Error(static_cast<int>(libc_errno));
    }
    auto dir = Dir::open(path);
    if (!dir)
      return Error(dir.error());
    return dir.value();
  }

  struct ::dirent *readdir(void *dir) const {
    if (hooks != nullptr)
      return hooks->gl_readdir(dir);
    auto entry = static_cast<Dir *>(dir)->read();
    return entry ? entry.value() : nullptr;
  }

  void closedir(void *dir) const {
    if (hooks != nullptr) {
      hooks->gl_closedir(dir);
      return;
    }
    static_cast<Dir *>(dir)->close();
  }

  int stat(const char *path, struct stat *buf) const {
    if (hooks != nullptr)
      return hooks->gl_stat(path, buf);
    return internal::stat_at(AT_FDCWD, path, 0, buf) ? 0 : -1;
  }

  bool is_directory(const char *path) const {
    struct stat buf;
    if (stat(path, &buf) != 0)
      return false;
    return S_ISDIR(buf.st_mode);
  }

  bool path_exists(const char *path) const {
    struct stat buf;
    return stat(path, &buf) == 0;
  }
};

} // namespace

// Whether the component holds a metacharacter, which is what decides between
// reading a directory and simply appending the name.
static bool has_meta(string_view component, bool noescape) {
  for (size_t i = 0; i < component.size(); ++i) {
    char c = component[i];
    if (c == '*' || c == '?' || c == '[')
      return true;
    if (!noescape && c == '\\')
      return true;
  }
  return false;
}

// Removes the backslashes an unescaped pattern used to quote metacharacters,
// so the result can be looked up as a literal name.
static char *unescape(string_view component, bool noescape) {
  if (noescape)
    return duplicate(component);
  char *out = reinterpret_cast<char *>(::malloc(component.size() + 1));
  if (out == nullptr)
    return nullptr;
  size_t len = 0;
  for (size_t i = 0; i < component.size(); ++i) {
    if (component[i] == '\\' && i + 1 < component.size())
      ++i;
    out[len++] = component[i];
  }
  out[len] = '\0';
  return out;
}

static int compare(const char *a, const char *b) {
  for (; *a != '\0' && *a == *b; ++a, ++b)
    ;
  return static_cast<int>(static_cast<unsigned char>(*a)) -
         static_cast<int>(static_cast<unsigned char>(*b));
}

static void sort(char **items, size_t count) {
  internal::unstable_sort(items, count, sizeof(char *),
                          [](const void *a, const void *b) {
                            return compare(*static_cast<char *const *>(a),
                                           *static_cast<char *const *>(b));
                          });
}

namespace {

struct Walk {
  int flags;
  int (*errfunc)(const char *, int);
  DirSource source;
  bool aborted = false;
  bool out_of_memory = false;
  // GLOB_TILDE_CHECK was given and a tilde names nobody.
  bool no_home = false;

  // Joins |prefix| and |name| into a freshly allocated path.
  char *join(string_view prefix, string_view name, bool mark_dir) {
    size_t len = prefix.size() + name.size();
    char *out = reinterpret_cast<char *>(::malloc(len + 2));
    if (out == nullptr)
      return nullptr;
    size_t at = 0;
    for (size_t i = 0; i < prefix.size(); ++i)
      out[at++] = prefix[i];
    for (size_t i = 0; i < name.size(); ++i)
      out[at++] = name[i];
    out[at] = '\0';
    if (mark_dir && (flags & GLOB_MARK) && at > 0 && out[at - 1] != '/' &&
        source.is_directory(out)) {
      out[at++] = '/';
      out[at] = '\0';
    }
    return out;
  }

  // Reports a directory which could not be read. Returns true if the walk
  // should stop.
  bool report(const char *path, int err) {
    if (errfunc != nullptr && errfunc(path, err) != 0)
      return true;
    return (flags & GLOB_ERR) != 0;
  }

  // Expands |pattern| against |prefix|, which already names an existing
  // directory and ends in '/' unless it is empty.
  void expand(string_view prefix, string_view pattern, PathList &out);

  // Expands |pattern| once for each way through its brace expressions.
  void expand_braces(string_view pattern, PathList &out);

  // Expands |pattern|, whose tilde stands for a home directory if the flags
  // say so.
  void expand_tilde(string_view pattern, PathList &out);
};

} // namespace

void Walk::expand(string_view prefix, string_view pattern, PathList &out) {
  if (aborted || out_of_memory)
    return;

  // The pattern ran out at a '/', which the prefix already carries, or was a
  // tilde alone, so the prefix is the whole match.
  if (pattern.empty()) {
    char *result = join(prefix, string_view(), true);
    if (result == nullptr) {
      out_of_memory = true;
      return;
    }
    if (!source.path_exists(result)) {
      ::free(result);
      return;
    }
    if (!out.append(result)) {
      ::free(result);
      out_of_memory = true;
    }
    return;
  }

  // Split off the first component and whatever follows it.
  size_t slash = pattern.find_first_of('/');
  bool last = slash == string_view::npos;
  string_view component = last ? pattern : string_view(pattern.data(), slash);
  string_view rest = last ? string_view()
                          : string_view(pattern.data() + slash + 1,
                                        pattern.size() - slash - 1);

  // Runs of slashes belong to the prefix, not to a component. They are kept
  // as written, except at the very start where a second leading slash is
  // dropped rather than left to mean something implementation defined.
  if (component.empty()) {
    bool leading_slash_run = prefix == "/";
    char *joined =
        leading_slash_run ? duplicate(prefix) : join(prefix, "/", false);
    if (joined == nullptr) {
      out_of_memory = true;
      return;
    }
    expand(string_view(joined), rest, out);
    ::free(joined);
    return;
  }

  const bool noescape = (flags & GLOB_NOESCAPE) != 0;

  if (!has_meta(component, noescape)) {
    // A literal component is looked up rather than searched for.
    char *literal = unescape(component, noescape);
    if (literal == nullptr) {
      out_of_memory = true;
      return;
    }
    char *joined = join(prefix, literal, last);
    ::free(literal);
    if (joined == nullptr) {
      out_of_memory = true;
      return;
    }
    if (last) {
      if (!source.path_exists(joined)) {
        ::free(joined);
        return;
      }
      if (!out.append(joined))
        ::free(joined), out_of_memory = true;
      return;
    }
    // No check that this names a directory: a component which cannot be
    // read is reported by the opendir below, which is the only place
    // GLOB_ERR is about. A literal final component never reads a directory
    // at all, so a missing one is simply not a match.
    char *with_slash = duplicate(string_view(joined), '/');
    ::free(joined);
    if (with_slash == nullptr) {
      out_of_memory = true;
      return;
    }
    expand(string_view(with_slash), rest, out);
    ::free(with_slash);
    return;
  }

  // A component with a metacharacter means reading the directory.
  const char *dirname = prefix.empty() ? "." : prefix.data();
  char *owned_dirname = nullptr;
  if (!prefix.empty()) {
    owned_dirname = duplicate(prefix);
    if (owned_dirname == nullptr) {
      out_of_memory = true;
      return;
    }
    dirname = owned_dirname;
  }

  auto opened = source.opendir(dirname);
  if (!opened) {
    if (report(dirname, opened.error()))
      aborted = true;
    ::free(owned_dirname);
    return;
  }

  void *dir = opened.value();

  char *pattern_text = unescape(component, /*noescape=*/true);
  if (pattern_text == nullptr) {
    source.closedir(dir);
    ::free(owned_dirname);
    out_of_memory = true;
    return;
  }
  const int fnmatch_flags = FNM_PATHNAME |
                            ((flags & GLOB_PERIOD) ? 0 : FNM_PERIOD) |
                            (noescape ? FNM_NOESCAPE : 0);

  PathList matches;
  while (struct ::dirent *entry = source.readdir(dir)) {
    string_view name(&entry->d_name[0]);
    if (!fnmatch_internal::Matcher(pattern_text, name.data(), fnmatch_flags)
             .run())
      continue;
    // Only a directory is of use where more of the pattern follows or the
    // caller asked for directories. Going by the entry's type avoids a stat,
    // which SELinux can refuse on a file in a directory that may be read. The
    // type is a hint, so an entry whose type is not known stays.
    if ((!last || (flags & GLOB_ONLYDIR)) && entry->d_type != DT_UNKNOWN &&
        entry->d_type != DT_DIR && entry->d_type != DT_LNK)
      continue;
    char *joined = join(prefix, name, last);
    if (joined == nullptr) {
      out_of_memory = true;
      break;
    }
    if (!matches.append(joined)) {
      ::free(joined);
      out_of_memory = true;
      break;
    }
  }
  source.closedir(dir);
  ::free(pattern_text);
  ::free(owned_dirname);

  if (out_of_memory) {
    matches.clear();
    return;
  }

  // Each directory's own matches are ordered, which is what makes the whole
  // result sorted without a pass over it at the end.
  if (!(flags & GLOB_NOSORT))
    sort(matches.data(), matches.size());

  for (size_t i = 0; i < matches.size(); ++i) {
    if (last) {
      if (!out.append(matches.at(i))) {
        out_of_memory = true;
        break;
      }
      matches.data()[i] = nullptr;
      continue;
    }
    if (source.is_directory(matches.at(i))) {
      char *with_slash = duplicate(string_view(matches.at(i)), '/');
      if (with_slash == nullptr) {
        out_of_memory = true;
        break;
      }
      expand(string_view(with_slash), rest, out);
      ::free(with_slash);
    }
    ::free(matches.at(i));
    matches.data()[i] = nullptr;
  }
  // Whatever moved to |out| or was freed is null here.
  matches.clear();
}

// The position of the comma or closing brace that ends the alternative which
// starts at |i|, past any brace expression inside it.
static size_t alternative_end(string_view pattern, size_t i, bool noescape) {
  size_t depth = 0;
  for (; i < pattern.size(); ++i) {
    const char c = pattern[i];
    if (c == '\\' && !noescape)
      ++i;
    else if (c == '{')
      ++depth;
    else if (depth == 0 && (c == ',' || c == '}'))
      return i;
    else if (c == '}')
      --depth;
  }
  return string_view::npos;
}

void Walk::expand_braces(string_view pattern, PathList &out) {
  const bool noescape = (flags & GLOB_NOESCAPE) != 0;
  size_t open = 0;
  size_t close = string_view::npos;
  for (; open < pattern.size(); ++open) {
    if (pattern[open] == '\\' && !noescape) {
      ++open;
      continue;
    }
    if (pattern[open] != '{')
      continue;
    // As in csh, "{}" stands for itself.
    if (open + 1 < pattern.size() && pattern[open + 1] == '}') {
      ++open;
      continue;
    }
    close = alternative_end(pattern, open + 1, noescape);
    while (close != string_view::npos && pattern[close] == ',')
      close = alternative_end(pattern, close + 1, noescape);
    break;
  }
  if (close == string_view::npos) {
    expand_tilde(pattern, out);
    return;
  }

  const string_view before = pattern.substr(0, open);
  const string_view after = pattern.substr(close + 1);
  for (size_t start = open + 1; start <= close;) {
    const size_t end = alternative_end(pattern, start, noescape);
    char *head = join(before, pattern.substr(start, end - start), false);
    char *whole = head == nullptr ? nullptr : join(head, after, false);
    ::free(head);
    if (whole == nullptr) {
      out_of_memory = true;
      return;
    }
    expand_braces(string_view(whole), out);
    ::free(whole);
    if (aborted || out_of_memory)
      return;
    start = end + 1;
  }
}

void Walk::expand_tilde(string_view pattern, PathList &out) {
  if ((flags & (GLOB_TILDE | GLOB_TILDE_CHECK)) == 0 || pattern.empty() ||
      pattern[0] != '~') {
    expand(string_view(), pattern, out);
    return;
  }

  const size_t slash = pattern.find_first_of('/');
  const bool alone = slash == string_view::npos;
  char *user =
      duplicate(alone ? pattern.substr(1) : pattern.substr(1, slash - 1));
  if (user == nullptr) {
    out_of_memory = true;
    return;
  }
  ScopedDynamicBuffer buffer;
  ErrorOr<const char *> home = pwd::home_directory(user, buffer);
  ::free(user);
  if (!home) {
    out_of_memory = true;
    return;
  }
  if (home.value() == nullptr) {
    if (flags & GLOB_TILDE_CHECK)
      no_home = true;
    else
      expand(string_view(), pattern, out);
    return;
  }

  // What the directory's name holds is literal, so it goes in as the prefix.
  const string_view directory(home.value());
  const bool add_slash = !alone && !directory.ends_with('/');
  char *prefix = join(directory, add_slash ? "/" : "", false);
  if (prefix == nullptr) {
    out_of_memory = true;
    return;
  }
  expand(string_view(prefix), alone ? string_view() : pattern.substr(slash + 1),
         out);
  ::free(prefix);
}

// Whether the pattern has a character that can match more than itself.
static bool has_magic(string_view pattern, bool noescape) {
  for (size_t i = 0; i < pattern.size(); ++i) {
    const char c = pattern[i];
    if (c == '*' || c == '?' || c == '[')
      return true;
    if (c == '\\' && !noescape)
      ++i;
  }
  return false;
}

namespace internal {

int glob_impl(const char *__restrict pattern, int flags,
              int (*errfunc)(const char *, int), glob_t *__restrict pglob) {
  if (pattern == nullptr || pglob == nullptr)
    return GLOB_NOSPACE;

  // A directory that cannot be opened is reported through errno, which is
  // how a gl_opendir callback says what went wrong. That is the walk's own
  // business and not a result, so the caller's value is put back.
  struct ErrnoRestorer {
    int saved = static_cast<int>(libc_errno);
    ~ErrnoRestorer() { libc_errno = saved; }
  } restore_errno;

  const bool appending = (flags & GLOB_APPEND) != 0;
  size_t offs = (flags & GLOB_DOOFFS) ? pglob->gl_offs : 0;
  if (!appending) {
    pglob->gl_pathc = 0;
    pglob->gl_pathv = nullptr;
    if (!(flags & GLOB_DOOFFS))
      pglob->gl_offs = 0;
  }

  PathList found;
  // The caller's own directory calls are used only when it asked for them
  // and supplied all five.
  const bool alt = (flags & GLOB_ALTDIRFUNC) != 0 && pglob != nullptr &&
                   pglob->gl_opendir != nullptr &&
                   pglob->gl_readdir != nullptr &&
                   pglob->gl_closedir != nullptr && pglob->gl_stat != nullptr;
  Walk walk{flags, errfunc, DirSource{alt ? pglob : nullptr}};
  if (flags & GLOB_BRACE)
    walk.expand_braces(string_view(pattern), found);
  else
    walk.expand_tilde(string_view(pattern), found);

  if (walk.out_of_memory) {
    found.clear();
    return GLOB_NOSPACE;
  }
  if (walk.aborted) {
    found.clear();
    return GLOB_ABORTED;
  }

  // With GLOB_NOCHECK a pattern which matched nothing stands for itself, and
  // with GLOB_NOMAGIC one that could only have matched itself does.
  const bool magic =
      has_magic(string_view(pattern), (flags & GLOB_NOESCAPE) != 0);
  if (found.size() == 0 && !walk.no_home &&
      ((flags & GLOB_NOCHECK) || ((flags & GLOB_NOMAGIC) && !magic))) {
    char *literal = duplicate(string_view(pattern));
    if (literal == nullptr || !found.append(literal)) {
      ::free(literal);
      found.clear();
      return GLOB_NOSPACE;
    }
  }
  if (found.size() == 0) {
    found.clear();
    if (!appending) {
      pglob->gl_pathc = 0;
      pglob->gl_pathv = nullptr;
    }
    return GLOB_NOMATCH;
  }

  size_t previous = appending ? pglob->gl_pathc : 0;
  size_t added = found.size();
  size_t total;
  size_t bytes;
  if (add_overflow(offs, previous + added, total) ||
      mul_overflow(total + 1, sizeof(char *), bytes) || total + 1 == 0) {
    found.clear();
    return GLOB_NOSPACE;
  }
  const bool starting = !appending || pglob->gl_pathv == nullptr;
  char **paths = reinterpret_cast<char **>(
      ::realloc(appending ? pglob->gl_pathv : nullptr, bytes));
  if (paths == nullptr) {
    found.clear();
    return GLOB_NOSPACE;
  }
  if (starting)
    for (size_t i = 0; i < offs; ++i)
      paths[i] = nullptr;
  for (size_t i = 0; i < added; ++i)
    paths[offs + previous + i] = found.at(i);
  paths[total] = nullptr;
  // The paths belong to pglob now, so the list must not free them.
  ::free(found.data());
  found.release();

  pglob->gl_pathv = paths;
  pglob->gl_pathc = previous + added;
  pglob->gl_flags = (flags & ~GLOB_MAGCHAR) | (magic ? GLOB_MAGCHAR : 0);
  return 0;
}

} // namespace internal

LLVM_LIBC_FUNCTION(int, glob,
                   (const char *__restrict pattern, int flags,
                    int (*errfunc)(const char *, int),
                    glob_t *__restrict pglob)) {
  return internal::glob_impl(pattern, flags, errfunc, pglob);
}

} // namespace LIBC_NAMESPACE_DECL
