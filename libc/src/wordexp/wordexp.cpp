//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of wordexp
///
//===----------------------------------------------------------------------===//
//
// What this does and does not do
// ------------------------------
// Tilde expansion, parameter expansion, field splitting, quote removal and
// pathname expansion, in that order.
//
// Command substitution is not performed. `$(...)` and `` `...` `` are
// answered with WRDE_CMDSUB whether or not the caller passed WRDE_NOCMD,
// and arithmetic expansion, which opens the same way, goes with them. A
// caller that wants a command run has to run it; nothing here will. That
// keeps the whole of this file free of any path that executes anything,
// which is not true of the two usual implementations: one hands the words
// to /bin/sh, and the other has had the refusal itself go wrong.
//
// Parameter expansion is `$NAME` and `${NAME}`. The forms which carry a
// word of their own, `${NAME:-word}` and the rest, are answered with
// WRDE_SYNTAX rather than quietly coming out wrong.
//
//===----------------------------------------------------------------------===//

#include "src/wordexp/wordexp.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/func/realloc.h"
#include "hdr/glob_macros.h"
#include "hdr/types/glob_t.h"
#include "hdr/types/size_t.h"
#include "hdr/types/wordexp_t.h"
#include "hdr/wordexp_macros.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/common.h"
#include "src/__support/dynamic_buffer.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/glob/glob.h"
#include "src/glob/globfree.h"
#include "src/pwd/home_directory.h"
#include "src/stdlib/environ_internal.h"
#include "src/string/memory_utils/inline_memcpy.h"
#include "src/string/string_length.h"

namespace LIBC_NAMESPACE_DECL {

// The default IFS. Nothing here reads the caller's, since a program has no
// way to set one that this would see.
static bool is_ifs(char c) { return c == ' ' || c == '\t' || c == '\n'; }

// A character which may only appear quoted, because unquoted it would mean
// something to a shell that this does not act on.
static bool is_special(char c) {
  switch (c) {
  case '|':
  case '&':
  case ';':
  case '<':
  case '>':
  case '(':
  case ')':
  case '{':
  case '}':
  case '\n':
    return true;
  default:
    return false;
  }
}

static bool is_name_start(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static bool is_name_char(char c) {
  return is_name_start(c) || (c >= '0' && c <= '9');
}

namespace {

// A string built up a piece at a time.
class Text {
  char *buf = nullptr;
  size_t len = 0;
  size_t cap = 0;

public:
  ~Text() { free(buf); }

  bool reserve(size_t want) {
    if (want <= cap)
      return true;
    size_t next = cap ? cap * 2 : 64;
    while (next < want)
      next *= 2;
    char *grown = reinterpret_cast<char *>(realloc(buf, next));
    if (grown == nullptr)
      return false;
    buf = grown;
    cap = next;
    return true;
  }

  bool push(char c) {
    if (!reserve(len + 1))
      return false;
    buf[len++] = c;
    return true;
  }

  bool append(const char *s) {
    for (; *s != '\0'; ++s)
      if (!push(*s))
        return false;
    return true;
  }

  void clear() { len = 0; }
  size_t size() const { return len; }

  // The text so far, terminated. It stays owned here.
  const char *c_str() {
    if (!reserve(len + 1))
      return nullptr;
    buf[len] = '\0';
    return buf;
  }
};

// The words as they accumulate. The caller's structure is only written once
// they are all there, since a call which fails must leave it as it was.
class Words {
  char **items = nullptr;
  size_t count = 0;
  size_t cap = 0;

public:
  ~Words() {
    for (size_t i = 0; i < count; ++i)
      free(items[i]);
    free(items);
  }

  // Takes a copy of `word`.
  bool add(const char *word) {
    if (count == cap) {
      const size_t next = cap ? cap * 2 : 16;
      char **grown =
          reinterpret_cast<char **>(realloc(items, next * sizeof(char *)));
      if (grown == nullptr)
        return false;
      items = grown;
      cap = next;
    }
    const size_t size = internal::string_length(word) + 1;
    char *copy = reinterpret_cast<char *>(malloc(size));
    if (copy == nullptr)
      return false;
    inline_memcpy(copy, word, size);
    items[count++] = copy;
    return true;
  }

  // Hands the words over, after those already there. The vector starts with
  // empty slots for the caller and ends with a null.
  bool move_to(wordexp_t *we) {
    const size_t used = we->we_offs + we->we_wordc;
    char **grown = reinterpret_cast<char **>(
        realloc(we->we_wordv, (used + count + 1) * sizeof(char *)));
    if (grown == nullptr)
      return false;
    if (we->we_wordv == nullptr)
      for (size_t i = 0; i < we->we_offs; ++i)
        grown[i] = nullptr;
    for (size_t i = 0; i < count; ++i)
      grown[used + i] = items[i];
    grown[used + count] = nullptr;
    we->we_wordv = grown;
    we->we_wordc += count;
    count = 0;
    return true;
  }
};

// One word as it is read, both as it stands and as a pattern, in which what was
// quoted has a backslash before it.
class Field {
  Text text;
  Text pattern;
  bool has_magic = false;

public:
  bool push_quoted(char c) {
    if ((c == '*' || c == '?' || c == '[' || c == ']' || c == '\\') &&
        !pattern.push('\\'))
      return false;
    return text.push(c) && pattern.push(c);
  }

  bool push(char c) {
    if (c == '\\')
      return push_quoted(c);
    if (c == '*' || c == '?' || c == '[')
      has_magic = true;
    return text.push(c) && pattern.push(c);
  }

  bool append_quoted(const char *s) {
    for (; *s != '\0'; ++s)
      if (!push_quoted(*s))
        return false;
    return true;
  }

  void clear() {
    text.clear();
    pattern.clear();
    has_magic = false;
  }

  size_t size() const { return text.size(); }
  const char *c_str() { return text.c_str(); }
  // Null when nothing in it matches more than itself.
  const char *glob_pattern() { return has_magic ? pattern.c_str() : nullptr; }
};

} // anonymous namespace

// Whether a dollar with this after it is only a dollar, being neither the start
// of a name nor one of the parameters that this does not have.
static bool is_plain_dollar(char next) {
  return !is_name_char(next) && next != '{' &&
         !cpp::string_view("*@#?-$!").contains(next);
}

// Everything the caller's directory would match, or the word itself when it
// matches nothing, which is what a shell does when nullglob is off.
static int add_field(Words &words, Field &field) {
  const char *word = field.c_str();
  if (word == nullptr)
    return WRDE_NOSPACE;
  const char *pattern = field.glob_pattern();
  if (pattern == nullptr)
    return words.add(word) ? 0 : WRDE_NOSPACE;

  glob_t g = {};
  const int rc = internal::glob_impl(pattern, 0, nullptr, &g);
  if (rc == GLOB_NOSPACE)
    return WRDE_NOSPACE;
  // No match, so the word stands as it is.
  bool added = rc == 0 || words.add(word);
  for (size_t i = 0; rc == 0 && added && i < g.gl_pathc; ++i)
    added = words.add(g.gl_pathv[g.gl_offs + i]);
  internal::globfree_impl(&g);
  return added ? 0 : WRDE_NOSPACE;
}

// Splits and expands `words` into `out`. Returns 0 or one of the errors.
static int expand(const char *words, int flags, Words &out) {
  Field field;
  bool field_open = false; // Something was written, even if it came to "".

  auto flush = [&](void) -> int {
    if (!field_open)
      return 0;
    const int rc = add_field(out, field);
    field.clear();
    field_open = false;
    return rc;
  };

  // Expands the name at `p` and writes it into the field. `p` is left on
  // the last character of the name.
  auto expand_name = [&](const char *&p) -> int {
    Text name;
    if (*p == '{') {
      ++p;
      for (; *p != '\0' && *p != '}'; ++p) {
        // The forms which carry a word of their own are not done here.
        if (!is_name_char(*p))
          return WRDE_SYNTAX;
        if (!name.push(*p))
          return WRDE_NOSPACE;
      }
      if (*p != '}' || *(p - 1) == '{')
        return WRDE_SYNTAX;
    } else if (is_plain_dollar(*p)) {
      --p;
      field_open = true;
      return field.push('$') ? 0 : WRDE_NOSPACE;
    } else {
      if (!is_name_start(*p))
        return WRDE_SYNTAX;
      for (; is_name_char(*(p + 1)); ++p)
        if (!name.push(*p))
          return WRDE_NOSPACE;
      if (!name.push(*p))
        return WRDE_NOSPACE;
    }

    const char *key = name.c_str();
    if (key == nullptr)
      return WRDE_NOSPACE;
    const char *value = internal::EnvironmentManager::get_instance().get(key);
    if (value == nullptr) {
      if ((flags & WRDE_UNDEF) != 0)
        return WRDE_BADVAL;
      return 0; // An unset variable comes to nothing.
    }
    // What a variable expands to is subject to field splitting.
    for (const char *v = value; *v != '\0'; ++v) {
      if (is_ifs(*v)) {
        int rc = flush();
        if (rc != 0)
          return rc;
        continue;
      }
      field_open = true;
      if (!field.push(*v))
        return WRDE_NOSPACE;
    }
    return 0;
  };

  for (const char *p = words; *p != '\0'; ++p) {
    char c = *p;

    // Command substitution, and the arithmetic which opens the same way.
    if (c == '`')
      return WRDE_CMDSUB;
    if (c == '$' && *(p + 1) == '(')
      return WRDE_CMDSUB;

    if (c == '\\') {
      if (*(p + 1) == '\0')
        return WRDE_SYNTAX;
      ++p;
      field_open = true;
      if (!field.push_quoted(*p))
        return WRDE_NOSPACE;
      continue;
    }

    if (c == '\'') {
      field_open = true;
      ++p;
      for (; *p != '\0' && *p != '\''; ++p)
        if (!field.push_quoted(*p))
          return WRDE_NOSPACE;
      if (*p != '\'')
        return WRDE_SYNTAX;
      continue;
    }

    if (c == '"') {
      field_open = true;
      ++p;
      for (; *p != '\0' && *p != '"'; ++p) {
        if (*p == '`')
          return WRDE_CMDSUB;
        if (*p == '$' && *(p + 1) == '(')
          return WRDE_CMDSUB;
        if (*p == '\\') {
          char next = *(p + 1);
          // Inside double quotes a backslash only escapes these.
          if (next == '$' || next == '`' || next == '"' || next == '\\') {
            ++p;
            if (!field.push_quoted(*p))
              return WRDE_NOSPACE;
            continue;
          }
          if (!field.push_quoted(*p))
            return WRDE_NOSPACE;
          continue;
        }
        if (*p == '$') {
          ++p;
          // No field splitting inside double quotes, so take the value
          // whole rather than going through expand_name.
          Text name;
          bool braced = (*p == '{');
          if (braced)
            ++p;
          if (!braced && is_plain_dollar(*p)) {
            --p;
            if (!field.push_quoted('$'))
              return WRDE_NOSPACE;
            continue;
          }
          if (!braced && !is_name_start(*p))
            return WRDE_SYNTAX;
          for (; *p != '\0'; ++p) {
            if (braced && *p == '}')
              break;
            if (!is_name_char(*p)) {
              if (braced)
                return WRDE_SYNTAX;
              break;
            }
            if (!name.push(*p))
              return WRDE_NOSPACE;
          }
          if (braced && (*p != '}' || *(p - 1) == '{'))
            return WRDE_SYNTAX;
          if (!braced)
            --p;
          const char *key = name.c_str();
          if (key == nullptr)
            return WRDE_NOSPACE;
          const char *value =
              internal::EnvironmentManager::get_instance().get(key);
          if (value == nullptr) {
            if ((flags & WRDE_UNDEF) != 0)
              return WRDE_BADVAL;
            continue;
          }
          if (!field.append_quoted(value))
            return WRDE_NOSPACE;
          continue;
        }
        if (!field.push_quoted(*p))
          return WRDE_NOSPACE;
      }
      if (*p != '"')
        return WRDE_SYNTAX;
      continue;
    }

    if (c == '$') {
      ++p;
      int rc = expand_name(p);
      if (rc != 0)
        return rc;
      continue;
    }

    if (c == '~' && field.size() == 0) {
      // A tilde stands for a home directory, but only at the front of a
      // field and only up to the first slash.
      Text user;
      const char *q = p + 1;
      for (; *q != '\0' && *q != '/' && !is_ifs(*q); ++q)
        if (!user.push(*q))
          return WRDE_NOSPACE;
      const char *who = user.c_str();
      if (who == nullptr)
        return WRDE_NOSPACE;
      ScopedDynamicBuffer user_buffer;
      ErrorOr<const char *> found = pwd::home_directory(who, user_buffer);
      if (!found)
        return WRDE_NOSPACE;
      const char *home = found.value();
      if (home != nullptr) {
        field_open = true;
        if (!field.append_quoted(home))
          return WRDE_NOSPACE;
        p = q - 1;
        continue;
      }
      // Nobody of that name, so the tilde is just a character.
    }

    // A newline is both, and a shell would end the command there.
    if (is_special(c))
      return WRDE_BADCHAR;

    if (is_ifs(c)) {
      int rc = flush();
      if (rc != 0)
        return rc;
      continue;
    }

    field_open = true;
    if (!field.push(c))
      return WRDE_NOSPACE;
  }

  return flush();
}

LLVM_LIBC_FUNCTION(int, wordexp,
                   (const char *__restrict words, wordexp_t *__restrict we,
                    int flags)) {
  if (words == nullptr || we == nullptr)
    return WRDE_SYNTAX;

  if ((flags & WRDE_REUSE) != 0) {
    // The caller says this came from an earlier call, so let go of that
    // before anything else.
    if (we->we_wordv != nullptr) {
      char **w = we->we_wordv + we->we_offs;
      for (; *w != nullptr; ++w)
        free(*w);
      free(we->we_wordv);
    }
    we->we_wordv = nullptr;
    we->we_wordc = 0;
  }

  Words out;
  int rc = expand(words, flags, out);
  // Only success and a lack of memory say anything about the structure, and a
  // caller may free it after either.
  if (rc != 0 && rc != WRDE_NOSPACE)
    return rc;

  if ((flags & WRDE_DOOFFS) == 0)
    we->we_offs = 0;
  if ((flags & WRDE_APPEND) == 0) {
    we->we_wordv = nullptr;
    we->we_wordc = 0;
  }
  if (rc == 0 && !out.move_to(we))
    rc = WRDE_NOSPACE;
  return rc;
}

} // namespace LIBC_NAMESPACE_DECL
