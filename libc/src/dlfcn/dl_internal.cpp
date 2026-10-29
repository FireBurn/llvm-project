//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Shared state of the dlfcn functions
///
//===----------------------------------------------------------------------===//

#include "src/dlfcn/dl_internal.h"

#include "config/app.h"
#include "src/__support/macros/config.h"
#include "src/unistd/environ.h"

namespace LIBC_NAMESPACE_DECL {
namespace dl {

// Recursive, because the initialisers of what was just loaded run while it is
// held, and an initialiser is entitled to call back into the loader: dlopen for
// something it needs, or dlsym for something it was given. A plain mutex would
// leave the one thread waiting on itself.
Mutex dl_mutex(false, /*is_recursive=*/true, false, false);
Mutex dl_write_lock(false, /*is_recursive=*/true, false, false);
const char *dl_last_error = nullptr;
uintptr_t dl_error_thread = 0;

static char dl_error_text[4352];

void set_error(const char *subject, const char *message) {
  size_t used = 0;
  auto append = [&used](const char *text) {
    for (; *text != '\0' && used + 1 < sizeof(dl_error_text); ++text)
      dl_error_text[used++] = *text;
  };
  append(subject);
  append(": ");
  append(message);
  dl_error_text[used] = '\0';
  set_error(dl_error_text);
}

int program_argc = 0;
char **program_argv = nullptr;

// An older loader does not say what the arguments are. The program's own
// startup code has recorded them by the time main runs.
void run_initialisers(const elf::Module &module) {
  int argc = program_argc;
  char **argv = program_argv;
  if (argv == nullptr && app.args != nullptr) {
    argc = static_cast<int>(app.args->argc);
    argv = reinterpret_cast<char **>(app.args->argv);
  }
  elf::run_initialisers(module, argc, argv, environ);
}

} // namespace dl
} // namespace LIBC_NAMESPACE_DECL
