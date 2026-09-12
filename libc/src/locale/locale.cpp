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

// The name the locale goes by and how wide a character is in it, which is all
// of a locale that is kept.
static __locale_data current = {{'C', '\0'}, false};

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

bool codeset_is_supported(cpp::string_view name) {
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

  static const char *const NAMES[NUM_LOCALE_CATEGORIES] = {
      "LC_CTYPE",   "LC_NUMERIC",  "LC_TIME",
      "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES"};
  if (category >= 0 && category < NUM_LOCALE_CATEGORIES) {
    const char *named = environment_value(NAMES[category]);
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

const char *set_locale_name(int category, cpp::string_view name) {
  if (name.empty()) {
    // The empty name means whatever the environment states, and the C locale
    // where it states nothing.
    const char *from_environment = locale_from_environment(category);
    name = from_environment == nullptr ? cpp::string_view("C")
                                       : cpp::string_view(from_environment);
  }

  if (!codeset_is_supported(name))
    return nullptr;

  size_t length = name.size();
  if (length >= MAX_LOCALE_NAME_SIZE)
    length = MAX_LOCALE_NAME_SIZE - 1;
  for (size_t i = 0; i < length; ++i)
    current.name[i] = name[i];
  current.name[length] = '\0';
  current.utf8 = name_states_utf8(name);

  // How wide a character is follows from the codeset, and callers size their
  // buffers by it.
  set_mb_cur_max(current.utf8 ? 4 : 1);
  set_global_locale(current.utf8 ? &utf8_locale : &c_locale);
  return current.name;
}

const char *current_locale_name() { return current.name; }

const char *current_codeset() {
  return name_states_utf8(cpp::string_view(current.name)) ? "UTF-8"
                                                          : "ANSI_X3.4-1968";
}

} // namespace internal

} // namespace LIBC_NAMESPACE_DECL
