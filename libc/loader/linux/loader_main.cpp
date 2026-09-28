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

#include "src/__support/elf/startup_linker.h"
#include "src/__support/elf/startup_stack.h"
#include "src/__support/macros/config.h"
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

  const size_t page_size =
      static_cast<size_t>(stack.auxval(AT_PAGESZ).value_or(FALLBACK_PAGE_SIZE));

  elf::StartupLinker linker(page_size, stack.envp(), &__llvm_libc_debug_state);
  if (!linker.link(stack, *image))
    die("loader: linking failed\n");

  return image->entry;
}

} // namespace LIBC_NAMESPACE_DECL
