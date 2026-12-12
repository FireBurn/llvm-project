//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Namespaces from Android's linker configuration.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_ELF_LD_CONFIG_NAMESPACES_H
#define LLVM_LIBC_SRC___SUPPORT_ELF_LD_CONFIG_NAMESPACES_H

#include "hdr/types/size_t.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {
namespace elf {

constexpr size_t MAX_CONFIG_NAMESPACES = 64;
constexpr size_t MAX_CONFIG_LINKS = 512;

struct ConfigNamespace {
  const char *name;
  bool isolated;
  bool visible;
  // Colon separated, empty where the file gives none.
  const char *search_paths;
  const char *permitted_paths;
};

struct ConfigLink {
  size_t from;
  size_t to;
  // Colon separated sonames. Not used where every library may be taken.
  const char *shared_libs;
  bool allow_all;
};

// Reads the namespaces of a program's section out of an ld.config.txt. The
// namespace called "default" comes first and is there whether or not the file
// mentions it. Strings are put in a pool the caller provides, as this is used
// before there is an allocator, and the file is taken a character at a time as
// it is large.
class NamespaceConfig {
public:
  LIBC_INLINE NamespaceConfig(const char *program, char *pool, size_t capacity)
      : program_(program), pool_(pool), capacity_(capacity) {
    add_namespace("default", 7);
  }

  LIBC_INLINE void feed(char c) {
    if (c == '\n') {
      take_line();
      return;
    }
    if (line_length_ + 1 < sizeof(line_))
      line_[line_length_++] = c;
    else
      failed_ = true;
  }

  // Ends the last line. Returns false where the program is in no section, or
  // something did not fit, in which case none of this is to be used.
  LIBC_INLINE bool finish() {
    take_line();
    return found_ && !failed_;
  }

  LIBC_INLINE size_t namespace_count() const { return namespace_count_; }
  LIBC_INLINE const ConfigNamespace &namespace_at(size_t i) const {
    return namespaces_[i];
  }
  LIBC_INLINE size_t link_count() const { return link_count_; }
  LIBC_INLINE const ConfigLink &link_at(size_t i) const { return links_[i]; }

private:
  // The lists of shared libraries run to several thousand characters.
  static constexpr size_t MAX_LINE = 16384;
  static constexpr size_t MAX_SECTION = 64;

  struct Text {
    const char *data;
    size_t size;

    LIBC_INLINE bool is(const char *other) const {
      for (size_t i = 0; i < size; ++i)
        if (other[i] == '\0' || other[i] != data[i])
          return false;
      return other[size] == '\0';
    }

    LIBC_INLINE bool drop_prefix(const char *prefix) {
      size_t n = 0;
      for (; prefix[n] != '\0'; ++n)
        if (n >= size || data[n] != prefix[n])
          return false;
      data += n;
      size -= n;
      return true;
    }

    LIBC_INLINE bool drop_suffix(const char *suffix) {
      size_t n = 0;
      while (suffix[n] != '\0')
        ++n;
      if (n > size)
        return false;
      for (size_t i = 0; i < n; ++i)
        if (data[size - n + i] != suffix[i])
          return false;
      size -= n;
      return true;
    }

    // The text up to `end`, which is taken off this one along with `end`.
    LIBC_INLINE Text split(char end) {
      size_t n = 0;
      while (n < size && data[n] != end)
        ++n;
      Text first = {data, n};
      const size_t used = n < size ? n + 1 : n;
      data += used;
      size -= used;
      return first;
    }

    LIBC_INLINE void trim() {
      while (size > 0 && is_space(data[0])) {
        ++data;
        --size;
      }
      while (size > 0 && is_space(data[size - 1]))
        --size;
    }

    LIBC_INLINE static bool is_space(char c) {
      return c == ' ' || c == '\t' || c == '\r';
    }
  };

  // Copies `first`, a separator where both have something, and `second` with
  // ${LIB} expanded, to the pool.
  LIBC_INLINE const char *join(const char *first, Text second) {
    const size_t start = used_;
    auto put = [&](char c) {
      if (used_ + 1 < capacity_)
        pool_[used_++] = c;
      else
        failed_ = true;
    };
    for (const char *p = first; *p != '\0'; ++p)
      put(*p);
    if (*first != '\0' && second.size != 0)
      put(':');
    while (second.size != 0) {
      if (second.drop_prefix("${LIB}")) {
        for (const char *p = sizeof(void *) == 8 ? "lib64" : "lib"; *p; ++p)
          put(*p);
        continue;
      }
      put(*second.data);
      ++second.data;
      --second.size;
    }
    if (used_ >= capacity_) {
      failed_ = true;
      return "";
    }
    pool_[used_++] = '\0';
    return pool_ + start;
  }

  LIBC_INLINE size_t add_namespace(const char *name, size_t size) {
    for (size_t i = 0; i < namespace_count_; ++i)
      if (Text{name, size}.is(namespaces_[i].name))
        return i;
    if (namespace_count_ >= MAX_CONFIG_NAMESPACES) {
      failed_ = true;
      return 0;
    }
    namespaces_[namespace_count_] = {join("", {name, size}), false, false, "",
                                     ""};
    return namespace_count_++;
  }

  LIBC_INLINE ConfigLink *add_link(size_t from, Text to_name) {
    const size_t to = add_namespace(to_name.data, to_name.size);
    for (size_t i = 0; i < link_count_; ++i)
      if (links_[i].from == from && links_[i].to == to)
        return &links_[i];
    if (link_count_ >= MAX_CONFIG_LINKS) {
      failed_ = true;
      return nullptr;
    }
    links_[link_count_] = {from, to, "", false};
    return &links_[link_count_++];
  }

  LIBC_INLINE void take_line() {
    Text line = {line_, line_length_};
    line_length_ = 0;
    line.trim();
    if (line.size == 0 || line.data[0] == '#')
      return;

    if (line.data[0] == '[') {
      selected_ = section_[0] != '\0' && line.drop_prefix("[") &&
                  line.drop_suffix("]") && line.is(section_);
      found_ = found_ || selected_;
      return;
    }

    Text key = line.split('=');
    Text value = line;
    const bool append = key.drop_suffix("+");
    key.trim();
    value.trim();

    if (key.drop_prefix("dir.")) {
      choose_section(key, value);
      return;
    }
    if (!selected_)
      return;

    if (key.is("additional.namespaces")) {
      while (value.size != 0) {
        Text name = value.split(',');
        name.trim();
        if (name.size != 0)
          add_namespace(name.data, name.size);
      }
      return;
    }
    if (!key.drop_prefix("namespace."))
      return;
    const Text name = key.split('.');
    const size_t index = add_namespace(name.data, name.size);
    ConfigNamespace &ns = namespaces_[index];
    if (key.is("isolated")) {
      ns.isolated = value.is("true");
    } else if (key.is("visible")) {
      ns.visible = value.is("true");
    } else if (key.is("search.paths")) {
      ns.search_paths = join(append ? ns.search_paths : "", value);
    } else if (key.is("permitted.paths")) {
      ns.permitted_paths = join(append ? ns.permitted_paths : "", value);
    } else if (key.is("links")) {
      while (value.size != 0) {
        Text target = value.split(',');
        target.trim();
        if (target.size != 0)
          add_link(index, target);
      }
    } else if (key.drop_prefix("link.")) {
      const Text target = key.split('.');
      ConfigLink *link = add_link(index, target);
      if (link == nullptr)
        return;
      if (key.is("shared_libs"))
        link->shared_libs = join(append ? link->shared_libs : "", value);
      else if (key.is("allow_all_shared_libs"))
        link->allow_all = value.is("true");
    }
  }

  // The first directory the program is under names its section.
  LIBC_INLINE void choose_section(Text section, Text directory) {
    if (section_[0] != '\0' || directory.size == 0)
      return;
    for (size_t i = 0; i < directory.size; ++i)
      if (program_[i] != directory.data[i])
        return;
    if (directory.data[directory.size - 1] != '/' &&
        program_[directory.size] != '/')
      return;
    if (section.size + 1 > sizeof(section_))
      return;
    for (size_t i = 0; i < section.size; ++i)
      section_[i] = section.data[i];
    section_[section.size] = '\0';
  }

  const char *program_;
  char *pool_;
  size_t capacity_;
  size_t used_ = 0;
  char line_[MAX_LINE];
  size_t line_length_ = 0;
  char section_[MAX_SECTION] = {};
  bool selected_ = false;
  bool found_ = false;
  bool failed_ = false;
  ConfigNamespace namespaces_[MAX_CONFIG_NAMESPACES];
  size_t namespace_count_ = 0;
  ConfigLink links_[MAX_CONFIG_LINKS];
  size_t link_count_ = 0;
};

} // namespace elf
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_ELF_LD_CONFIG_NAMESPACES_H
