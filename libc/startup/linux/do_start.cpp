//===-- Implementation file of do_start -----------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "startup/linux/do_start.h"
#include "config/linux/app.h"
#include "hdr/elf_proxy.h"
#include "hdr/link_macros.h"
#include "hdr/pthread_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/sys_auxv_macros.h"
#include "hdr/sys_mman_macros.h"
#include "hdr/types/struct_link_map.h"
#include "hdr/types/struct_r_debug.h"
#include "src/__support/OSUtil/linux/auxv.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/exit_group.h"
#include "src/__support/OSUtil/syscall.h"
#include "src/__support/elf/module.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/architectures.h"
#include "src/__support/threads/linux/futex_utils.h"
#include "src/__support/threads/robust_list.h"
#include "src/__support/threads/stack_size.h"
#include "src/__support/threads/tcb.h"
#include "src/__support/threads/thread.h"
#ifdef __ANDROID__
#include "src/android/debuggerd_hook.h"
#endif
#include "src/compat/program_name.h"
#include "src/link/_r_debug.h"
#include "src/stdlib/atexit.h"
#include "src/stdlib/exit.h"
#include "src/unistd/environ.h"
#include "startup/linux/gnu_property_section.h"
#include "startup/linux/irelative.h"
#ifdef LIBC_STARTUP_STATIC_PIE
#include "startup/linux/relocate_static_pie.h"
#endif
#include <linux/prctl.h>
#include <sys/syscall.h>

extern "C" int main(int argc, char **argv, char **envp);

extern "C" {
// These arrays are present in the .init_array and .fini_array sections.
// The symbols are inserted by linker when it sees references to them.
extern uintptr_t __preinit_array_start[];
extern uintptr_t __preinit_array_end[];
extern uintptr_t __init_array_start[];
extern uintptr_t __init_array_end[];
extern uintptr_t __fini_array_start[];
extern uintptr_t __fini_array_end[];
// The executable's DT_INIT and DT_FINI, from crti.o and crtn.o. Weak, since
// an executable linked without them has neither.
[[gnu::weak, gnu::visibility("hidden")]] void _init(void);
[[gnu::weak, gnu::visibility("hidden")]] void _fini(void);
// https://refspecs.linuxbase.org/elf/gabi4+/ch5.dynamic.html#dynamic_section
// This symbol is provided by the dynamic linker. It can be undefined depending
// on how the program is loaded exactly.
[[gnu::weak,
  gnu::visibility("hidden")]] extern const ElfW(Dyn) _DYNAMIC[]; // NOLINT

// Debuggers look for this function by name. Carefully consider any changes.
void _r_debug_state() { // NOLINT
  asm volatile("");
}
}

namespace LIBC_NAMESPACE_DECL {

static struct link_map main_map;

using InitCallback = void(int, char **, char **);
using FiniCallback = void(void);

static intptr_t load_bias;

// Finds what the executable's DT_INIT or DT_FINI names. That is _init or _fini
// unless the linker was told otherwise. A static executable has only those.
static uintptr_t dynamic_entry(intptr_t tag, FiniCallback *symbol) {
  if (_DYNAMIC != nullptr)
    for (const ElfW(Dyn) *dyn = _DYNAMIC; dyn->d_tag != DT_NULL; ++dyn)
      if (dyn->d_tag == tag)
        return static_cast<uintptr_t>(load_bias) + dyn->d_un.d_ptr;
  return reinterpret_cast<uintptr_t>(symbol);
}

static void call_init_array_callbacks(int argc, char **argv, char **env) {
  size_t preinit_array_size = __preinit_array_end - __preinit_array_start;
  for (size_t i = 0; i < preinit_array_size; ++i)
    reinterpret_cast<InitCallback *>(__preinit_array_start[i])(argc, argv, env);
  // Between the two arrays.
  if (uintptr_t init = dynamic_entry(DT_INIT, _init))
    reinterpret_cast<InitCallback *>(init)(argc, argv, env);
  size_t init_array_size = __init_array_end - __init_array_start;
  for (size_t i = 0; i < init_array_size; ++i)
    reinterpret_cast<InitCallback *>(__init_array_start[i])(argc, argv, env);
}

// Runs the finalisers of modules[first, count) in the reverse of the order
// they were initialised in, leaving out the executable and anything closed.
static void finalise_range(const elf::ModuleSet &set, size_t first,
                           size_t count) {
  constexpr size_t MAX_ORDERED = 256;
  if (count <= first)
    return;
  if (count - first > MAX_ORDERED) {
    for (size_t i = count; i > first; --i)
      if (i - 1 != 0 && set.references[i - 1] != 0)
        elf::run_finalisers(set.modules[i - 1]);
    return;
  }
  size_t order[MAX_ORDERED];
  bool visited[MAX_ORDERED];
  elf::init_order(set.modules, first, count, order, visited);
  for (size_t i = count - first; i > 0; --i) {
    size_t index = order[i - 1];
    if (index != 0 && set.references[index] != 0)
      elf::run_finalisers(set.modules[index]);
  }
}

// The finalisers of the shared objects still loaded, which run after the
// executable's own: those opened later and never closed first, then those
// loaded at startup, each in the reverse of the order they were initialised in.
static void call_module_finalisers() {
  elf::ModuleSet *set = elf::process_modules();
  if (set == nullptr || !set->linked)
    return;
  finalise_range(*set, set->static_count, set->count);
  finalise_range(*set, 0, set->static_count);
}

static void call_fini_array_callbacks() {
  size_t fini_array_size = __fini_array_end - __fini_array_start;
  for (size_t i = fini_array_size; i > 0; --i)
    reinterpret_cast<FiniCallback *>(__fini_array_start[i - 1])();
  if (uintptr_t fini = dynamic_entry(DT_FINI, _fini))
    reinterpret_cast<FiniCallback *>(fini)();
  call_module_finalisers();
}

static ThreadAttributes main_thread_attrib;
static Futex main_thread_clear_tid(1);
static TLSDescriptor tls;

[[noreturn]] void do_start() {
#ifdef LIBC_STARTUP_STATIC_PIE
  relocate_static_pie();
#endif
  auto tid = syscall_impl<long>(SYS_gettid);
  if (tid <= 0)
    linux_syscalls::exit_group(1);
  main_thread_attrib.tid = static_cast<int>(tid);
  main_thread_attrib.platform_data = &main_thread_clear_tid;
  main_thread_attrib.detach_state =
      static_cast<uint32_t>(DetachState::JOINABLE);
  syscall_impl<long>(SYS_set_tid_address, &main_thread_clear_tid.val);

  // After the argv array, is a 8-byte long NULL value before the array of env
  // values. The end of the env values is marked by another 8-byte long NULL
  // value. We step over it (the "+ 1" below) to get to the env values.
  uintptr_t *env_ptr = app.args->argv + app.args->argc + 1;
  uintptr_t *env_end_marker = env_ptr;
  app.env_ptr = env_ptr;
  while (*env_end_marker)
    ++env_end_marker;

  // Initialize the POSIX global declared in unistd.h. A dynamic loader has
  // already set it, and the initialisers that it ran may have changed it, or
  // cleared it.
  const elf::ModuleSet *linked = elf::process_modules();
  if (linked == nullptr || !linked->linked)
    environ = reinterpret_cast<char **>(env_ptr);

  if (app.args->argc > 0 && app.args->argv[0] != 0)
    set_program_name(reinterpret_cast<char *>(app.args->argv[0]));

  // After the env array, is the aux-vector. The end of the aux-vector is
  // denoted by an AT_NULL entry.
  ElfW(Phdr) *program_hdr_table = nullptr;
  uintptr_t program_hdr_count = 0;
  unsigned long hwcap = 0;
  unsigned long hwcap2 = 0;
  const char *execfn = nullptr;
  auxv::Vector::initialize_unsafe(
      reinterpret_cast<const auxv::Entry *>(env_end_marker + 1));
  auxv::Vector auxvec;
  for (const auto &aux_entry : auxvec) {
    switch (aux_entry.type) {
    case AT_PHDR:
      program_hdr_table = reinterpret_cast<ElfW(Phdr) *>(aux_entry.val);
      break;
    case AT_PHNUM:
      program_hdr_count = aux_entry.val;
      break;
    case AT_PAGESZ:
      app.page_size = aux_entry.val;
      break;
    case AT_HWCAP:
      hwcap = aux_entry.val;
      break;
    case AT_HWCAP2:
      hwcap2 = aux_entry.val;
      break;
    case AT_EXECFN:
      execfn = reinterpret_cast<const char *>(aux_entry.val);
      break;
    default:
      break; // TODO: Read other useful entries from the aux vector.
    }
  }
  // AT_EXECFN is typically the last thing on the stack. Round it up to the
  // next page boundary.
  uintptr_t stack_addr =
      (reinterpret_cast<uintptr_t>(execfn) + app.page_size - 1) &
      ~(app.page_size - 1);
  main_thread_attrib.stack = reinterpret_cast<void *>(stack_addr);
  main_thread_attrib.stacksize = PTHREAD_STACK_DYNAMIC_NP;

  intptr_t base = 0;
  app.tls.size = 0;
  ElfW(Phdr) *tls_phdr = nullptr;
  [[maybe_unused]] ElfW(Phdr) *gnu_property_phdr = nullptr;

  for (uintptr_t i = 0; i < program_hdr_count; ++i) {
    ElfW(Phdr) &phdr = program_hdr_table[i];
    if (phdr.p_type == PT_PHDR)
      base = reinterpret_cast<intptr_t>(program_hdr_table) - phdr.p_vaddr;
    if (phdr.p_type == PT_DYNAMIC && _DYNAMIC)
      base = reinterpret_cast<intptr_t>(_DYNAMIC) - phdr.p_vaddr;
    if (phdr.p_type == PT_TLS)
      tls_phdr = &phdr;
    if (phdr.p_type == PT_GNU_PROPERTY)
      gnu_property_phdr = &phdr;
    // TODO: adjust PT_GNU_STACK
  }
  load_bias = base;

  // A loader has already described every module it mapped.
  if (_r_debug.r_map == nullptr) {
    main_map.l_addr = base;
    main_map.l_name = const_cast<char *>("");
    main_map.l_ld = const_cast<ElfW(Dyn) *>(_DYNAMIC);
    main_map.l_next = nullptr;
    main_map.l_prev = nullptr;

    _r_debug.r_version = 1;
    _r_debug.r_map = &main_map;
    _r_debug.r_brk = reinterpret_cast<uintptr_t>(&_r_debug_state);
    _r_debug.r_state = r_debug::RT_CONSISTENT;
    _r_debug.r_ldbase = base;
  }

#ifdef LIBC_TARGET_ARCH_IS_AARCH64
  // Without this the kernel's default tag mask lets IRG produce only tag 0,
  // which defeats the allocator's tag scheme and makes it reject its own
  // chunk headers. Tag checking stays off, so no fault is raised until a
  // process asks for it.
  constexpr unsigned long LIBC_HWCAP2_MTE = 1UL << 18;
  if (hwcap2 & LIBC_HWCAP2_MTE)
    LIBC_NAMESPACE::syscall_impl<long>(SYS_prctl, PR_SET_TAGGED_ADDR_CTRL,
                                       PR_TAGGED_ADDR_ENABLE | PR_MTE_TCF_NONE |
                                           (0xfffeUL << PR_MTE_TAG_SHIFT),
                                       0, 0, 0);
#endif

  // Process IRELATIVE relocations (ifunc resolvers).
  // Skips when no ifuncs are present in the binary.
  if (reinterpret_cast<uintptr_t>(__rela_iplt_start) !=
      reinterpret_cast<uintptr_t>(__rela_iplt_end))
    apply_irelative_relocs(base, __rela_iplt_start, __rela_iplt_end, hwcap,
                           hwcap2);

  // The linker does not define those symbols for a static PIE, where these
  // relocations are among the others. Only a program without an interpreter
  // has to look at them itself.
  if (!has_interpreter && _DYNAMIC != nullptr) {
    const ElfW(Rela) *rela = nullptr;
    size_t rela_size = 0;
    // With some options lld puts them with those of the PLT.
    const ElfW(Rela) *plt_rela = nullptr;
    size_t plt_rela_size = 0;
    for (const ElfW(Dyn) *dyn = _DYNAMIC; dyn->d_tag != DT_NULL; ++dyn) {
      if (dyn->d_tag == DT_RELA)
        rela = reinterpret_cast<const ElfW(Rela) *>(base + dyn->d_un.d_ptr);
      else if (dyn->d_tag == DT_RELASZ)
        rela_size = dyn->d_un.d_val;
      else if (dyn->d_tag == DT_JMPREL)
        plt_rela = reinterpret_cast<const ElfW(Rela) *>(base + dyn->d_un.d_ptr);
      else if (dyn->d_tag == DT_PLTRELSZ)
        plt_rela_size = dyn->d_un.d_val;
    }
    if (rela != nullptr)
      apply_irelative_relocs(base, rela, rela + rela_size / sizeof(ElfW(Rela)),
                             hwcap, hwcap2);
    if (plt_rela != nullptr)
      apply_irelative_relocs(base, plt_rela,
                             plt_rela + plt_rela_size / sizeof(ElfW(Rela)),
                             hwcap, hwcap2);
  }

  // A dynamically linked executable often has no thread local storage of its
  // own, because what it uses lives in libc.so instead. There is then no
  // PT_TLS here to describe.
  if (tls_phdr != nullptr) {
    app.tls.address = tls_phdr->p_vaddr + base;
    app.tls.size = tls_phdr->p_memsz;
    app.tls.init_size = tls_phdr->p_filesz;
    app.tls.align = tls_phdr->p_align ? tls_phdr->p_align : 1;
  } else {
    app.tls.align = 1;
  }

  // Thread local storage has to be sized across every loaded module, which
  // only a loader can see. Where one linked the process it has already set
  // the thread pointer, and setting it again here would replace a block sized
  // for the whole process with one sized for the executable alone.
  if (linked == nullptr || !linked->linked) {
    // This descriptor has to be static since its cleanup function cannot
    // capture the context.
    init_tls(tls);
    if (!set_thread_ptr(tls.tp))
      linux_syscalls::exit_group(1);
  }

  // Whichever set the thread pointer, the loader or the code above, the
  // control block is reached through it. Where there is a loader, libc
  // described this thread before the initialisers of what it loaded ran, and
  // they may already hold the pthread_t it gave them. That description is
  // kept, with what only this code knows added to it.
  ThreadAttributes *attrib = get_tcb()->attrib;
  if (attrib == nullptr) {
    get_tcb()->attrib = &main_thread_attrib;
    robust::register_list(&main_thread_attrib);
  } else {
    attrib->tid = main_thread_attrib.tid;
    attrib->platform_data = main_thread_attrib.platform_data;
    attrib->detach_state.store(main_thread_attrib.detach_state.load());
    attrib->stack = main_thread_attrib.stack;
    attrib->stacksize = main_thread_attrib.stacksize;
  }

  // This needs to happen before the init array callbacks, as global
  // constructors can already create threads.
  init_default_stacksize();

  // We want the fini array callbacks to be run after other atexit
  // callbacks are run. So, we register them before running the init
  // array callbacks as they can potentially register their own atexit
  // callbacks.
  atexit(&call_fini_array_callbacks);

#ifdef __ANDROID__
  debuggerd_hook::install();
#endif

  call_init_array_callbacks(static_cast<int>(app.args->argc),
                            reinterpret_cast<char **>(app.args->argv),
                            reinterpret_cast<char **>(env_ptr));

  int retval = main(static_cast<int>(app.args->argc),
                    reinterpret_cast<char **>(app.args->argv),
                    reinterpret_cast<char **>(env_ptr));

  exit(retval);
}

} // namespace LIBC_NAMESPACE_DECL
