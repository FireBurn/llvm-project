//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Entry point of the startup dynamic linker
///
//===----------------------------------------------------------------------===//

#include "loader/linux/loader_main.h"

#include "hdr/sys_auxv_macros.h"
#include "src/__support/OSUtil/io.h"
#include "src/__support/OSUtil/linux/auxv.h"
#include "src/__support/OSUtil/syscall.h"

#include "src/__support/elf/load_module.h"
#include "src/__support/elf/startup_linker.h"
#include "src/__support/elf/startup_stack.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/architectures.h"
#include <linux/prctl.h>
#include <sys/syscall.h>

// The compiler copies and clears larger structures, the loaded modules among
// them, with calls to memcpy and memset, and the loader has no libc to take
// them from. They may be reached before relocation, so they are hidden like the
// rest.
extern "C" __attribute__((visibility("hidden"))) void *
memcpy(void *__restrict dest, const void *__restrict src, __SIZE_TYPE__ count) {
  auto *d = static_cast<unsigned char *>(dest);
  auto *s = static_cast<const unsigned char *>(src);
  for (__SIZE_TYPE__ i = 0; i < count; ++i)
    d[i] = s[i];
  return dest;
}

extern "C" __attribute__((visibility("hidden"))) void *
memset(void *dest, int value, __SIZE_TYPE__ count) {
  auto *d = static_cast<unsigned char *>(dest);
  for (__SIZE_TYPE__ i = 0; i < count; ++i)
    d[i] = static_cast<unsigned char>(value);
  return dest;
}

namespace LIBC_NAMESPACE_DECL {

// The kernel always supplies AT_PAGESZ, but a sane value costs nothing.
static constexpr size_t FALLBACK_PAGE_SIZE = 4096;

// The loader deliberately depends on nothing outside itself, so this is the
// syscall rather than libc's exit: there is no libc yet.
[[noreturn]] static void die(const char *message) {
  write_to_stderr(message);
  for (;;)
    syscall_impl<long>(SYS_exit_group, 127);
}

// Supplied by the linker: where the loader itself was mapped.
extern "C" const char __ehdr_start[];

// Called when the loader was run as a command, `ld.so program args`, so the
// kernel described the loader to itself instead of a program. Maps the named
// program and rewrites the stack to look as it would if the kernel had started
// that program through this loader: argv without the loader's own name, and an
// auxiliary vector that describes the program.
static elf::StartupStack run_program_directly(void *stack_pointer,
                                              size_t page_size) {
  elf::StartupStack stack = elf::StartupStack::from(stack_pointer);
  if (stack.argc() < 2)
    die("usage: ld-llvm-libc-<arch>.so.1 program [arguments...]\n");

  const char *path = stack.argv()[1];
  auto program = elf::map_module(path, page_size, /*shared_object_only=*/true);
  if (!program.has_value())
    die("loader: cannot load the program, which must be a position "
        "independent executable\n");

  // Move everything after argv[0] down over it, so the stack pointer the
  // kernel gave stays the one the program is entered with. Only the last word
  // is left behind, past the end of the vector.
  auto *words = reinterpret_cast<uintptr_t *>(stack_pointer);
  const uintptr_t *end = reinterpret_cast<const uintptr_t *>(stack.auxv());
  while (end[0] != AT_NULL)
    end += 2;
  end += 2;
  for (uintptr_t *word = words + 2; word < end; ++word)
    word[-1] = word[0];
  words[0] = stack.argc() - 1;

  stack = elf::StartupStack::from(stack_pointer);
  const elf::LoadedModule &loaded = program.value();
  for (ElfW(auxv_t) *entry = stack.auxv(); entry->a_type != AT_NULL; ++entry) {
    switch (entry->a_type) {
    case AT_PHDR:
      entry->a_un.a_val = reinterpret_cast<uintptr_t>(loaded.phdrs);
      break;
    case AT_PHNUM:
      entry->a_un.a_val = loaded.phnum;
      break;
    case AT_ENTRY:
      entry->a_un.a_val = loaded.entry;
      break;
    case AT_BASE:
      entry->a_un.a_val = reinterpret_cast<uintptr_t>(__ehdr_start);
      break;
    case AT_EXECFN:
      entry->a_un.a_val = reinterpret_cast<uintptr_t>(stack.argv()[0]);
      break;
    }
  }
  return stack;
}

extern "C" {
// Debuggers break on this, and look for it in the loader by name.
[[gnu::noinline]] void __llvm_libc_debug_state() {
  asm volatile("" ::: "memory");
}
[[gnu::alias("__llvm_libc_debug_state"), gnu::visibility("default")]] void
_dl_debug_state();
}

uintptr_t loader_link(void *stack_pointer) {
  elf::StartupStack stack = elf::StartupStack::from(stack_pointer);
  const size_t page_size =
      static_cast<size_t>(stack.auxval(AT_PAGESZ).value_or(FALLBACK_PAGE_SIZE));

#ifdef LIBC_TARGET_ARCH_IS_AARCH64
  // The libraries this loads run their initialisers, and so reach the
  // allocator, before the program's own startup code runs. With the kernel's
  // default tag mask the allocator's tags and its pointers disagree on a CPU
  // that has MTE, and its first free reports a corrupted chunk header. Allow
  // tags 1-15 here, ahead of all of them, with tag checks left off.
  constexpr unsigned long LIBC_HWCAP2_MTE = 1UL << 18;
  if (stack.auxval(AT_HWCAP2).value_or(0) & LIBC_HWCAP2_MTE)
    syscall_impl<long>(SYS_prctl, PR_SET_TAGGED_ADDR_CTRL,
                       PR_TAGGED_ADDR_ENABLE | PR_MTE_TCF_NONE |
                           (0xfffeUL << PR_MTE_TAG_SHIFT),
                       0, 0, 0);
#endif

  // Only a loader which is the program has no interpreter base.
  if (stack.auxval(AT_BASE).value_or(0) == 0)
    stack = run_program_directly(stack_pointer, page_size);

  // The kernel sets this for a program that has more privileges than its
  // caller, such as a set-user-ID one.
  if (stack.auxval(AT_SECURE).value_or(1) != 0)
    stack.remove_unsafe_environment();

  // Resolvers of indirect functions are given the hardware capabilities.
  auxv::Vector::initialize_unsafe(
      reinterpret_cast<const auxv::Entry *>(stack.auxv()));

  auto image = elf::executable_from(stack);
  if (!image)
    die("loader: the kernel did not describe the executable\n");

  // A program run directly rather than through this loader has no entry for
  // us to hand control to.
  if (image->entry == 0)
    die("loader: no entry point\n");

  elf::StartupLinker linker(page_size, stack.envp(), &__llvm_libc_debug_state);
  if (!linker.link(stack, *image))
    die("loader: linking failed\n");

  return image->entry;
}

} // namespace LIBC_NAMESPACE_DECL
