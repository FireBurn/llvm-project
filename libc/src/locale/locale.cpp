//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of static locale instances and locale category data.
///
//===----------------------------------------------------------------------===//

#include "src/locale/locale.h"

#include "config/app.h"
#include "hdr/locale_macros.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/common.h"
#include "src/__support/ctype_utils.h"
#include "src/__support/macros/config.h"
#include "src/locale/locale_data.h"
#include "src/stdlib/mb_cur_max.h"

namespace LIBC_NAMESPACE_DECL {

__locale_t c_locale(&C_CTYPE_DATA, &C_NUMERIC_DATA, &C_TIME_DATA, nullptr,
                    &C_MONETARY_DATA, &C_MESSAGES_DATA);

__locale_t utf8_locale(&UTF8_CTYPE_DATA, &C_NUMERIC_DATA, &C_TIME_DATA, nullptr,
                       &C_MONETARY_DATA, &C_MESSAGES_DATA);

#ifdef LIBC_CONF_ENABLE_RUNTIME_LOCALE
static locale_t global_locale =
    DEFAULT_LOCALE_IS_UTF8 ? &utf8_locale : &c_locale;

static LIBC_THREAD_LOCAL locale_t thread_locale = nullptr;
#endif

locale_t get_global_locale() {
#ifdef LIBC_CONF_ENABLE_RUNTIME_LOCALE
  return global_locale;
#else
  return DEFAULT_LOCALE_IS_UTF8 ? &utf8_locale : &c_locale;
#endif
}

void set_global_locale([[maybe_unused]] locale_t loc) {
#ifdef LIBC_CONF_ENABLE_RUNTIME_LOCALE
  global_locale = loc;
#endif
}

locale_t get_thread_locale() {
#ifdef LIBC_CONF_ENABLE_RUNTIME_LOCALE
  return thread_locale;
#else
  return nullptr;
#endif
}

void set_thread_locale([[maybe_unused]] locale_t loc) {
#ifdef LIBC_CONF_ENABLE_RUNTIME_LOCALE
  thread_locale = loc;
#endif
}

// The categories setlocale takes, LC_CTYPE to LC_MESSAGES.
static constexpr int NUM_LOCALE_CATEGORIES = 6;

// Each category keeps its own name, which is what callers are told when they
// ask, and what a composite LC_ALL string is built from.
// Where a program starts, which is the locale the configuration names.
static constexpr __locale_data default_entry() {
  __locale_data entry = {};
  for (size_t i = 0;
       i < DEFAULT_LOCALE_NAME.size() && i + 1 < MAX_LOCALE_NAME_SIZE; ++i)
    entry.name[i] = DEFAULT_LOCALE_NAME[i];
  entry.utf8 = DEFAULT_LOCALE_IS_UTF8;
  return entry;
}

static __locale_data current[NUM_LOCALE_CATEGORIES] = {
    default_entry(), default_entry(), default_entry(),
    default_entry(), default_entry(), default_entry()};

static const char *const CATEGORY_NAMES[NUM_LOCALE_CATEGORIES] = {
    "LC_CTYPE",   "LC_NUMERIC",  "LC_TIME",
    "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES"};

// "LC_CTYPE=a;LC_NUMERIC=b;..." at its longest.
static char composite[NUM_LOCALE_CATEGORIES * (MAX_LOCALE_NAME_SIZE + 16)];

namespace internal {

// The part of a name after the full stop, without any modifier that follows
// it. Empty where the name states no codeset.
static cpp::string_view codeset_of(cpp::string_view name) {
  size_t stop = name.find_first_of('.');
  if (stop == cpp::string_view::npos)
    return cpp::string_view();
  cpp::string_view codeset = name.substr(stop + 1);
  size_t at = codeset.find_first_of('@');
  if (at != cpp::string_view::npos)
    codeset = codeset.substr(0, at);
  return codeset;
}

// Compares without regard to case, or to the punctuation character sets are
// written with either way.
static bool same_codeset(cpp::string_view codeset, const char *expected) {
  size_t read = 0;
  for (size_t i = 0; i < codeset.size(); ++i) {
    const char ch = internal::tolower(codeset[i]);
    if (ch == '-' || ch == '_' || ch == '.')
      continue;
    if (expected[read] == '\0' || ch != expected[read])
      return false;
    ++read;
  }
  return expected[read] == '\0';
}

// Whether the language and territory part of a name is one a locale has:
// "C", "POSIX", or "ll" or "lll" with an optional "_CC" after it. There is no
// locale data to look a name up in, but a name that is no locale's, such as
// "invalid", is still refused, which is how programs find out that a locale
// is not there.
static bool names_a_locale(cpp::string_view name) {
  if (name.empty())
    return true;
  size_t end = 0;
  while (end < name.size() && name[end] != '.' && name[end] != '@')
    ++end;
  cpp::string_view base = name.substr(0, end);
  if (base == cpp::string_view("C") || base == cpp::string_view("POSIX"))
    return true;
  size_t i = 0;
  while (i < base.size() && base[i] >= 'a' && base[i] <= 'z')
    ++i;
  if (i < 2 || i > 3)
    return false;
  if (i == base.size())
    return true;
  if (base[i] != '_')
    return false;
  const size_t territory = base.size() - i - 1;
  if (territory < 2 || territory > 3)
    return false;
  for (size_t j = i + 1; j < base.size(); ++j)
    if (!((base[j] >= 'A' && base[j] <= 'Z') ||
          (base[j] >= '0' && base[j] <= '9')))
      return false;
  return true;
}

bool codeset_is_supported(cpp::string_view name) {
  if (!names_a_locale(name))
    return false;
  cpp::string_view codeset = codeset_of(name);
  if (codeset.empty())
    return true;
  return same_codeset(codeset, "utf8") || same_codeset(codeset, "ascii") ||
         same_codeset(codeset, "usascii") || same_codeset(codeset, "646") ||
         same_codeset(codeset, "ansix341968");
}

namespace {

// What the environment says a variable is, or nullptr where it says nothing.
// The environment is read directly rather than through getenv, so a program
// that keeps its own environment and defines getenv itself, as a shell does,
// does not end up with two of them.
const char *environment_value(const char *name) {
  // The startup pointer is kept current by setenv and unsetenv, which the
  // public environ is only when the build asks for one.
  char **env = reinterpret_cast<char **>(app.env_ptr);
  if (env == nullptr)
    return nullptr;
  for (char **entry = env; *entry != nullptr; ++entry) {
    const char *at = *entry;
    size_t i = 0;
    while (name[i] != '\0' && at[i] == name[i])
      ++i;
    if (name[i] == '\0' && at[i] == '=')
      return at + i + 1;
  }
  return nullptr;
}

} // anonymous namespace

const char *locale_from_environment(int category) {
  // LC_ALL overrides the rest where it says anything at all.
  const char *all = environment_value("LC_ALL");
  if (all != nullptr && *all != '\0')
    return all;

  if (category >= 0 && category < NUM_LOCALE_CATEGORIES) {
    const char *named = environment_value(CATEGORY_NAMES[category]);
    if (named != nullptr && *named != '\0')
      return named;
  }

  const char *lang = environment_value("LANG");
  if (lang != nullptr && *lang != '\0')
    return lang;
  return nullptr;
}

bool name_states_utf8(cpp::string_view name) {
  return same_codeset(codeset_of(name), "utf8");
}

static void store_name(int category, cpp::string_view name) {
  // POSIX is the C locale by another name, and is reported as "C", because
  // programs compare the name with that.
  if (name == cpp::string_view("POSIX"))
    name = cpp::string_view("C");
  __locale_data &entry = current[category];
  size_t length = name.size();
  if (length >= MAX_LOCALE_NAME_SIZE)
    length = MAX_LOCALE_NAME_SIZE - 1;
  for (size_t i = 0; i < length; ++i)
    entry.name[i] = name[i];
  entry.name[length] = '\0';
  entry.utf8 = name_states_utf8(name);

  // How wide a character is follows from the codeset of LC_CTYPE, and
  // callers size their buffers by it.
  if (category == LC_CTYPE) {
    set_mb_cur_max(entry.utf8 ? 4 : 1);
    set_global_locale(entry.utf8 ? &utf8_locale : &c_locale);
  }
}

static cpp::string_view name_or_environment(int category,
                                            cpp::string_view name) {
  if (!name.empty())
    return name;
  // The empty name means whatever the environment states, and the C locale
  // where it states nothing.
  const char *from_environment = locale_from_environment(category);
  return from_environment == nullptr ? cpp::string_view("C")
                                     : cpp::string_view(from_environment);
}

static int category_named(cpp::string_view name) {
  for (int i = 0; i < NUM_LOCALE_CATEGORIES; ++i)
    if (name == cpp::string_view(CATEGORY_NAMES[i]))
      return i;
  return -1;
}

namespace {

struct CompositePart {
  int category;
  cpp::string_view name;
};

} // namespace

// A composite is "LC_CTYPE=a;LC_NUMERIC=b", the form setlocale answers LC_ALL
// in when the categories differ. Every part is checked before any is taken.
static bool parse_composite(cpp::string_view text, CompositePart *parts,
                            size_t &count) {
  count = 0;
  while (!text.empty()) {
    size_t stop = text.find_first_of(';');
    cpp::string_view part =
        stop == cpp::string_view::npos ? text : text.substr(0, stop);
    text = stop == cpp::string_view::npos ? cpp::string_view()
                                          : text.substr(stop + 1);
    if (part.empty())
      continue;
    size_t equals = part.find_first_of('=');
    if (equals == cpp::string_view::npos || count == NUM_LOCALE_CATEGORIES)
      return false;
    int category = category_named(part.substr(0, equals));
    cpp::string_view name = part.substr(equals + 1);
    if (category < 0 || name.empty() || !codeset_is_supported(name))
      return false;
    parts[count++] = {category, name};
  }
  return count != 0;
}

static bool set_from_composite(cpp::string_view text) {
  CompositePart parts[NUM_LOCALE_CATEGORIES];
  size_t count;
  if (!parse_composite(text, parts, count))
    return false;
  for (size_t i = 0; i < count; ++i)
    store_name(parts[i].category, parts[i].name);
  return true;
}

const char *current_locale_name(int category) {
  if (category >= 0 && category < NUM_LOCALE_CATEGORIES)
    return current[category].name;

  // LC_ALL is one name where the categories agree. Where they differ it is each
  // category's.
  bool all_same = true;
  for (int i = 1; i < NUM_LOCALE_CATEGORIES; ++i)
    if (cpp::string_view(current[i].name) != cpp::string_view(current[0].name))
      all_same = false;
  if (all_same)
    return current[0].name;

  size_t at = 0;
  for (int i = 0; i < NUM_LOCALE_CATEGORIES; ++i) {
    if (i != 0)
      composite[at++] = ';';
    for (const char *c = CATEGORY_NAMES[i]; *c != '\0'; ++c)
      composite[at++] = *c;
    composite[at++] = '=';
    for (const char *c = current[i].name; *c != '\0'; ++c)
      composite[at++] = *c;
  }
  composite[at] = '\0';
  return composite;
}

cpp::string_view ctype_name_of(cpp::string_view name) {
  CompositePart parts[NUM_LOCALE_CATEGORIES];
  size_t count;
  if (!parse_composite(name, parts, count))
    return name;
  for (size_t i = 0; i < count; ++i)
    if (parts[i].category == LC_CTYPE)
      return parts[i].name;
  return "C";
}

bool locale_name_is_supported(cpp::string_view name) {
  if (name.find_first_of('=') == cpp::string_view::npos)
    return codeset_is_supported(name);
  CompositePart parts[NUM_LOCALE_CATEGORIES];
  size_t count;
  return parse_composite(name, parts, count);
}

const char *set_locale_name(int category, cpp::string_view name) {
  if (category == LC_ALL) {
    if (name.find_first_of('=') != cpp::string_view::npos)
      return set_from_composite(name) ? current_locale_name(LC_ALL) : nullptr;

    // With the empty name each category looks to the environment for its
    // own, so they can come out different.
    for (int i = 0; i < NUM_LOCALE_CATEGORIES; ++i)
      if (!codeset_is_supported(name_or_environment(i, name)))
        return nullptr;
    for (int i = 0; i < NUM_LOCALE_CATEGORIES; ++i)
      store_name(i, name_or_environment(i, name));
    return current_locale_name(LC_ALL);
  }

  if (category < 0 || category >= NUM_LOCALE_CATEGORIES)
    return nullptr;
  cpp::string_view chosen = name_or_environment(category, name);
  if (!codeset_is_supported(chosen))
    return nullptr;
  store_name(category, chosen);
  return current[category].name;
}

bool ctype_is_utf8() { return current[LC_CTYPE].utf8; }

const char *current_codeset() {
  return current[LC_CTYPE].utf8 ? "UTF-8" : "ANSI_X3.4-1968";
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
