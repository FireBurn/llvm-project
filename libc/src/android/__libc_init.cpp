//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// The startup code of a program linked against bionic calls __libc_init
/// rather than doing the work itself. Where there is a loader it has already
/// set up thread local storage, the environment and the first thread. What is
/// left is to finish describing the process, run the executable's
/// initialisers, which bionic's linker would have, arrange for the finalisers,
/// and call main. A static executable has had none of that done, and takes the
/// same path as one starting from crt1.o.
///
//===----------------------------------------------------------------------===//

#include "src/android/__libc_init.h"

#include "config/app.h"
#include "hdr/elf_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/OSUtil/linux/auxv.h"
#include "src/__support/OSUtil/syscall.h"
#include "src/__support/common.h"
#include "src/__support/elf/finalise.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/linux/futex_utils.h"
#include "src/__support/threads/linux/shadow_call_stack.h"
#include "src/__support/threads/thread.h"
#include "src/android/debuggerd_hook.h"
#include "src/compat/init_main_thread.h"
#include "src/stdlib/atexit.h"
#include "src/stdlib/exit.h"
#include "src/unistd/environ.h"
#include "startup/linux/do_start.h"

#include <sys/syscall.h>

namespace LIBC_NAMESPACE_DECL {

using Finaliser = void (*)();
using Initialiser = void (*)(int, char **, char **);

static Finaliser *executable_finalisers;
static Futex main_thread_clear_tid(1);

static void run_finalisers() {
  const Finaliser sentinel = reinterpret_cast<Finaliser>(~uintptr_t(0));
  Finaliser *array = executable_finalisers;
  if (array != nullptr && array[0] == sentinel) {
    size_t count = 1;
    while (array[count] != nullptr)
      ++count;
    while (--count > 0)
      if (array[count] != sentinel)
        array[count]();
  }
  elf::call_module_finalisers();
}

static void run_array(const elf::Module &module, ElfW(Sxword) address_tag,
                      ElfW(Sxword) size_tag, int argc, char **argv,
                      char **envp) {
  auto array = module.dynamic().address(address_tag);
  auto size = module.dynamic().value(size_tag);
  if (!array || !size)
    return;
  auto *functions = reinterpret_cast<Initialiser *>(*array);
  for (size_t i = 0; i < *size / sizeof(Initialiser); ++i)
    if (elf::is_structor(reinterpret_cast<void *>(functions[i])))
      functions[i](argc, argv, envp);
}

LLVM_LIBC_FUNCTION(void, __libc_init,
                   (void *raw_args, void (*)(),
                    int (*program)(int, char **, char **),
                    const BionicStructors *structors)) {
  app.args = reinterpret_cast<Args *>(raw_args);
  // Nothing has set the thread pointer in a static executable. The arrays
  // `structors` names are the ones the linker's own symbols name, and
  // `program` is main, so do_start needs neither.
  const elf::ModuleSet *set = elf::process_modules();
  if (set == nullptr || !set->linked)
    do_start();
  // The loader has done this already for a dynamic executable.
  scs::install();
  app.env_ptr = app.args->argv + app.args->argc + 1;
  app.page_size = auxv::get(AT_PAGESZ).value_or(app.page_size);
  if (app.tls.align == 0)
    app.tls.align = 1;

  const int argc = static_cast<int>(app.args->argc);
  char **argv = reinterpret_cast<char **>(app.args->argv);
  char **envp = reinterpret_cast<char **>(app.env_ptr);
  if (environ == nullptr)
    environ = envp;

  // What pthread_join and pthread_detach need of the first thread.
  internal::init_main_thread();
  if (ThreadAttributes *attrib = get_tcb()->attrib) {
    attrib->platform_data = &main_thread_clear_tid;
    attrib->detach_state.store(static_cast<uint32_t>(DetachState::JOINABLE));
    syscall_impl<long>(SYS_set_tid_address, &main_thread_clear_tid.val);
  }

  // For a dynamic executable the crash handler is installed here, before any
  // of the executable's own initialisers can crash.
  debuggerd_hook::install();

  if (structors != nullptr)
    executable_finalisers = structors->fini_array;
  // Registered before the initialisers, so as to run after anything they
  // register.
  atexit(&run_finalisers);

  run_array(set->modules[0], DT_PREINIT_ARRAY, DT_PREINIT_ARRAYSZ, argc, argv,
            envp);
  run_array(set->modules[0], DT_INIT_ARRAY, DT_INIT_ARRAYSZ, argc, argv, envp);

  exit(program(argc, argv, envp));
}

} // namespace LIBC_NAMESPACE_DECL
