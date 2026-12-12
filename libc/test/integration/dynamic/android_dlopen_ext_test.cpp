//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Tests android_dlopen_ext: loading from a file descriptor and from an offset
/// in one, into a reserved address range, with a RELRO file written and then
/// used, and that RTLD_NODELETE keeps an object mapped past dlclose.
///
//===----------------------------------------------------------------------===//

#include "check.h"

#include <android/dlext.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

using Add = int (*)(int, int);

static constexpr size_t PAGE = 4096;
static constexpr size_t RESERVED = size_t(16) << 20;

static int add_through(void *handle) {
  Add add = reinterpret_cast<Add>(dlsym(handle, "llvm_libc_dl_add"));
  return add != nullptr ? add(1, 2) : -1;
}

// A file holding the shared object after `offset` bytes of padding.
static int object_at(size_t offset) {
  char name[] = "/tmp/llvm-libc-dlext-XXXXXX";
  int out = mkstemp(name);
  if (out < 0)
    return -1;
  unlink(name);
  int in = open(LIBC_TEST_DL_OBJECT, O_RDONLY | O_CLOEXEC);
  if (in < 0)
    return -1;
  if (ftruncate(out, static_cast<off_t>(offset)) != 0)
    return -1;
  lseek(out, static_cast<off_t>(offset), SEEK_SET);
  char buffer[4096];
  for (;;) {
    ssize_t n = read(in, buffer, sizeof(buffer));
    if (n <= 0)
      break;
    if (write(out, buffer, static_cast<size_t>(n)) != n)
      return -1;
  }
  close(in);
  return out;
}

// Loads the shared object under `name` from a descriptor, with what `info`
// asks besides. The build may link the test objects to never be unloaded, so
// each load has a name of its own rather than count on an earlier one gone.
static void *load_as(const char *name, android_dlextinfo info) {
  int fd = open(LIBC_TEST_DL_OBJECT, O_RDONLY | O_CLOEXEC);
  info.flags |= ANDROID_DLEXT_USE_LIBRARY_FD;
  info.library_fd = fd;
  void *handle = android_dlopen_ext(name, RTLD_NOW, &info);
  close(fd);
  return handle;
}

static void *reserve() {
  void *at =
      mmap(nullptr, RESERVED, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  return at == MAP_FAILED ? nullptr : at;
}

extern "C" int main() {
  // The object is taken from the descriptor, whatever the name says.
  {
    int fd = open(LIBC_TEST_DL_OBJECT, O_RDONLY | O_CLOEXEC);
    CHECK(fd >= 0);
    android_dlextinfo info = {};
    info.flags = ANDROID_DLEXT_USE_LIBRARY_FD;
    info.library_fd = fd;
    void *handle = android_dlopen_ext("/not/a/real/name.so", RTLD_NOW, &info);
    CHECK(handle != nullptr);
    if (handle) {
      CHECK(add_through(handle) == 3);
      CHECK(dlclose(handle) == 0);
    }
    close(fd);
  }

  // And from an offset in the file, which has to be a page.
  {
    int fd = object_at(2 * PAGE);
    CHECK(fd >= 0);
    android_dlextinfo info = {};
    info.flags =
        ANDROID_DLEXT_USE_LIBRARY_FD | ANDROID_DLEXT_USE_LIBRARY_FD_OFFSET;
    info.library_fd = fd;
    info.library_fd_offset = static_cast<off64_t>(2 * PAGE);
    void *handle = android_dlopen_ext("embedded.so", RTLD_NOW, &info);
    CHECK(handle != nullptr);
    if (handle) {
      CHECK(add_through(handle) == 3);
      CHECK(dlclose(handle) == 0);
    }
    info.library_fd_offset = static_cast<off64_t>(2 * PAGE + 1);
    CHECK(android_dlopen_ext("misaligned.so", RTLD_NOW, &info) == nullptr);
    CHECK(dlerror() != nullptr);
    close(fd);
  }

  // Into the range given, which stays reserved after the object is closed.
  void *range = reserve();
  CHECK(range != nullptr);
  if (range) {
    android_dlextinfo info = {};
    info.flags = ANDROID_DLEXT_RESERVED_ADDRESS;
    info.reserved_addr = range;
    info.reserved_size = RESERVED;
    void *handle = load_as("reserved.so", info);
    CHECK(handle != nullptr);
    if (handle) {
      uintptr_t where =
          reinterpret_cast<uintptr_t>(dlsym(handle, "llvm_libc_dl_add"));
      uintptr_t base = reinterpret_cast<uintptr_t>(range);
      CHECK(where >= base && where < base + RESERVED);
      CHECK(add_through(handle) == 3);
      CHECK(dlclose(handle) == 0);
      // Nothing else can be placed over what was given back.
      void *again =
          mmap(range, PAGE, PROT_NONE,
               MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
      CHECK(again == MAP_FAILED);
    }
    // A range too small for the object is an error.
    info.reserved_size = PAGE;
    CHECK(load_as("small.so", info) == nullptr);
    CHECK(dlerror() != nullptr);
  }

  // A RELRO file is written by one load and used by the next. Where the first
  // stays mapped the second is somewhere else and finds nothing to share, which
  // is not an error.
  void *relro_range = reserve();
  CHECK(relro_range != nullptr);
  if (relro_range) {
    char name[] = "/tmp/llvm-libc-relro-XXXXXX";
    int relro = mkstemp(name);
    CHECK(relro >= 0);
    unlink(name);
    android_dlextinfo info = {};
    info.flags = ANDROID_DLEXT_RESERVED_ADDRESS | ANDROID_DLEXT_WRITE_RELRO;
    info.reserved_addr = relro_range;
    info.reserved_size = RESERVED;
    info.relro_fd = relro;
    void *first = load_as("relro-written.so", info);
    CHECK(first != nullptr);
    if (first) {
      CHECK(add_through(first) == 3);
      CHECK(dlclose(first) == 0);
    }
    CHECK(lseek(relro, 0, SEEK_END) > 0);
    info.flags = ANDROID_DLEXT_USE_RELRO;
    info.reserved_addr = nullptr;
    info.reserved_size = 0;
    void *second = load_as("relro-used.so", info);
    CHECK(second != nullptr);
    if (second) {
      CHECK(add_through(second) == 3);
      CHECK(dlclose(second) == 0);
    }
    // Writing and using at once is not a thing.
    info.flags = ANDROID_DLEXT_RESERVED_ADDRESS | ANDROID_DLEXT_WRITE_RELRO |
                 ANDROID_DLEXT_USE_RELRO;
    CHECK(load_as("relro-both.so", info) == nullptr);
    CHECK(dlerror() != nullptr);
    close(relro);
  }

  // An object opened with RTLD_NODELETE is still there after dlclose.
  {
    void *handle = dlopen(LIBC_TEST_DL_OBJECT, RTLD_NOW | RTLD_NODELETE);
    CHECK(handle != nullptr);
    if (handle) {
      Add add = reinterpret_cast<Add>(dlsym(handle, "llvm_libc_dl_add"));
      CHECK(add != nullptr);
      CHECK(dlclose(handle) == 0);
      if (add)
        CHECK(add(1, 2) == 3);
    }
  }

  return failures == 0 ? 0 : 1;
}
