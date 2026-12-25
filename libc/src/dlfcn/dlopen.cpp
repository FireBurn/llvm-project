//===-- Implementation of dlopen ------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "dlopen.h"

#include "hdr/dlfcn_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/struct_stat.h"
#include "src/__support/CPP/mutex.h"
#include "src/__support/CPP/optional.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/newfstatat.h"
#include "src/__support/common.h"
#include "src/__support/elf/bind.h"
#include "src/__support/elf/load_module.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/elf/relro.h"
#include "src/__support/elf/scope.h"
#include "src/__support/elf/search.h"
#include "src/__support/elf/static_tls.h"
#include "src/__support/elf/thread_pointer.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/linux/setxid.h"
#include "src/dlfcn/dl_internal.h"
#include "src/dlfcn/dl_namespace.h"
#include "src/dlfcn/lazy_bind.h"
#include "src/link/_r_debug.h"
#include "src/link/link_maps.h"
#include "src/unistd/environ.h"

namespace LIBC_NAMESPACE_DECL {

using dl::canonical;
using dl::default_namespace;
using dl::link_allows;
using dl::Namespace;
using dl::namespace_of_address;
using dl::namespace_sees_loaded;
using dl::NamespaceLink;
using dl::path_accessible;
using elf::same_name;

static constexpr size_t PATH_BUFFER = 4096;

// The path with the "." and ".." components and the doubled slashes taken
// out, without asking the filesystem. Returns false when it does not fit.
static bool normalise(const char *path, char *out) {
  size_t length = 0;
  const bool absolute = path[0] == '/';
  if (absolute)
    out[length++] = '/';
  const size_t root = length;
  for (const char *p = path; *p != '\0';) {
    while (*p == '/')
      ++p;
    const char *start = p;
    while (*p != '\0' && *p != '/')
      ++p;
    const size_t size = static_cast<size_t>(p - start);
    if (size == 0 || (size == 1 && start[0] == '.'))
      continue;
    if (size == 2 && start[0] == '.' && start[1] == '.') {
      // Back over the last component, unless it is one that stays.
      size_t end = length;
      if (end > root && out[end - 1] == '/')
        --end;
      size_t begin = end;
      while (begin > root && out[begin - 1] != '/')
        --begin;
      if (begin < end &&
          !(end - begin == 2 && out[begin] == '.' && out[begin + 1] == '.')) {
        length = begin;
        continue;
      }
      if (absolute)
        continue;
    }
    if (length + size + 2 >= PATH_BUFFER)
      return false;
    if (length > root && out[length - 1] != '/')
      out[length++] = '/';
    for (size_t i = 0; i < size; ++i)
      out[length++] = start[i];
  }
  out[length] = '\0';
  return true;
}

// Whether two paths are the same once their "." and ".." are taken out.
static bool same_file(const char *known, const char *wanted) {
  if (known == nullptr || wanted == nullptr)
    return false;
  bool slash = false;
  for (const char *p = wanted; *p != '\0'; ++p)
    slash = slash || *p == '/';
  if (!slash || known[0] != '/')
    return false;
  char a[PATH_BUFFER];
  char b[PATH_BUFFER];
  if (!normalise(known, a) || !normalise(wanted, b))
    return false;
  return same_name(a, b);
}

static Namespace *owner_of(const elf::ModuleSet &set, size_t index) {
  return canonical(static_cast<Namespace *>(set.mappings[index].ns));
}

// Calls `visit` with each path the object `name` stands for could be at in
// `ns`, until it returns true. In the default namespace that is where a
// loader looks without namespaces: the asking object's run path, the
// environment's path, the system's path file and the default directories. In
// any other it is the namespace's own directories and the asking object's run
// path. A path is not offered where an isolated namespace may not load it.
template <typename Visit>
static bool visit_candidates_in(const Namespace &ns, const char *name,
                                const elf::Requester *requester,
                                const char *library_origin,
                                const char *library_path,
                                elf::SystemPaths *system_paths, Visit &&visit) {
  if (name == nullptr)
    return false;
  const bool is_default = &ns == default_namespace();
  auto allowed = [&](const char *path) {
    return path_accessible(ns, path) && visit(path);
  };
  for (const char *p = name; *p != '\0'; ++p)
    if (*p == '/')
      return allowed(name);

  if (requester != nullptr && elf::visit_rpaths(*requester, name, allowed))
    return true;
  if (elf::visit_path_list(ns.ld_library_path, name, nullptr, allowed))
    return true;
  if (is_default &&
      elf::visit_path_list(library_path, name, library_origin, allowed))
    return true;
  if (requester != nullptr &&
      elf::visit_path_list(elf::runpath_of(requester->module()), name,
                           requester->origin(requester->index), allowed))
    return true;
  if (is_default && system_paths != nullptr &&
      elf::visit_path_list(system_paths->list(), name, nullptr, allowed))
    return true;
  if (elf::visit_path_list(ns.default_library_path, name, nullptr, allowed))
    return true;
  if (is_default)
    for (const char *dir : elf::DEFAULT_SEARCH_PATHS) {
      char path[elf::MAX_SEARCH_PATH];
      if (elf::join_path(dir, name, path, sizeof(path)) && allowed(path))
        return true;
    }
  return false;
}

namespace {

// Where the next object of one dlopen is to come from and go.
struct Loading {
  const internal::OpenExtras *extra = nullptr;
  // How much of the reserved memory has been used.
  size_t used = 0;
  // How many objects this has loaded.
  size_t count = 0;

  // Fills in `source` for the next one, or returns false when it needs
  // nothing special.
  bool next(elf::LoadSource &source, elf::Placement &placement) const {
    if (extra == nullptr)
      return false;
    const bool first = count == 0;
    if (first) {
      source.fd = extra->library_fd;
      source.fd_offset = static_cast<off_t>(extra->library_fd_offset);
    }
    if (extra->reserved_address != nullptr && (first || extra->recursive)) {
      placement.address = static_cast<char *>(extra->reserved_address) + used;
      placement.room = extra->reserved_size - used;
      placement.only_a_hint = extra->only_a_hint;
      source.placement = &placement;
    }
    return true;
  }

  // Whether the next one is an open file, with the name only a label for it.
  bool from_descriptor() const {
    return extra != nullptr && extra->library_fd >= 0 && count == 0;
  }

  void loaded(const elf::MappedModule &mapping) {
    ++count;
    if (mapping.in_caller_space)
      used += mapping.reservation_size;
  }
};

} // namespace

// Loads the object from the first place in the namespace it is found.
static cpp::optional<elf::LoadedModule>
find_and_load_in(const Namespace &ns, const char *name,
                 const elf::Requester *requester, const char *library_origin,
                 const char *library_path, elf::SystemPaths *system_paths,
                 size_t page_size, Loading &loading) {
  elf::LoadedModule found;
  elf::LoadSource source;
  elf::Placement placement;
  const bool special = loading.next(source, placement);
  auto load = [&](const char *path) {
    auto loaded =
        elf::load_module(path, page_size, special ? &source : nullptr);
    if (!loaded.has_value())
      return false;
    found = loaded.value();
    return true;
  };
  // An open file is what to load, whatever the name would be found as.
  const bool ok = source.fd >= 0
                      ? load(name)
                      : visit_candidates_in(ns, name, requester, library_origin,
                                            library_path, system_paths, load);
  if (!ok)
    return cpp::nullopt;
  found.module.found_as(name);
  loading.loaded(found.mapping);
  return found;
}

// Whether a loaded module came from the file with this device and inode.
static bool is_file(const elf::ModuleSet &set, size_t index, uint64_t device,
                    uint64_t inode) {
  uint64_t loaded_device = set.mappings[index].device;
  uint64_t loaded_inode = set.mappings[index].inode;
  if (loaded_inode == 0) {
    // It is only a part of the file.
    if (loaded_device != 0)
      return false;
    // The kernel mapped it, so its path is all there is to go by.
    const char *known = set.modules[index].name();
    struct stat existing;
    if (known == nullptr || known[0] != '/' ||
        !linux_syscalls::newfstatat(AT_FDCWD, known, &existing, 0))
      return false;
    loaded_device = existing.st_dev;
    loaded_inode = existing.st_ino;
  }
  return loaded_device == device && loaded_inode == inode;
}

// The index of a module which `ns` counts as loaded and which is `name`: by
// the path it was opened under, the file that path comes to, or the name it
// says it goes by. Failing that, a module which is the file `name` would be
// loaded from, found by device and inode so that a link to a library that is
// already open, or a second name for it, is the library and not another copy
// of it. An object reached by two paths has to be one object, as it holds the
// program's state of whatever it defines.
static bool find_loaded(const elf::ModuleSet &set, const Namespace &ns,
                        const char *name, const elf::Requester *requester,
                        const char *library_origin, const char *library_path,
                        elf::SystemPaths *system_paths, size_t &found) {
  for (size_t i = 0; i < set.count; ++i) {
    if (!namespace_sees_loaded(&ns, owner_of(set, i)))
      continue;
    if (set.modules[i].goes_by(name) ||
        same_file(set.modules[i].name(), name)) {
      found = i;
      return true;
    }
  }

  uint64_t device = 0;
  uint64_t inode = 0;
  if (!visit_candidates_in(ns, name, requester, library_origin, library_path,
                           system_paths, [&](const char *path) {
                             struct stat file;
                             if (!linux_syscalls::newfstatat(AT_FDCWD, path,
                                                             &file, 0) ||
                                 (file.st_mode & S_IFMT) != S_IFREG)
                               return false;
                             device = file.st_dev;
                             inode = file.st_ino;
                             return true;
                           }))
    return false;
  for (size_t i = 0; i < set.count; ++i) {
    if (!namespace_sees_loaded(&ns, owner_of(set, i)))
      continue;
    if (is_file(set, i, device, inode)) {
      found = i;
      return true;
    }
  }
  return false;
}

// Finds the loaded module that came from `offset` in the file open as `fd`.
static bool find_open_file(const elf::ModuleSet &set, const Namespace &ns,
                           int fd, long long offset, size_t &found) {
  struct stat file;
  if (!linux_syscalls::newfstatat(fd, "", &file, AT_EMPTY_PATH))
    return false;
  const uint64_t embedded =
      offset == 0 ? 0 : elf::embedded_id(file, static_cast<off_t>(offset));
  for (size_t i = 0; i < set.count; ++i) {
    const char *soname = set.modules[i].soname();
    if (!namespace_sees_loaded(&ns, owner_of(set, i)) &&
        (soname == nullptr ||
         !dl::namespace_provides(&ns, owner_of(set, i), soname)))
      continue;
    const bool same = offset == 0 ? is_file(set, i, file.st_dev, file.st_ino)
                                  : set.mappings[i].inode == 0 &&
                                        set.mappings[i].device == embedded;
    if (same) {
      found = i;
      return true;
    }
  }
  return false;
}

// Makes room for one more module, moving the set onto the heap once the fixed
// block the startup linker filled in is full. The arrays are reached through
// pointers precisely so that they can be replaced here; nothing that holds
// the load lock may hold a pointer into them across this call.
//
// The arrays that were replaced are not freed. __tls_get_addr and the
// creation of a thread read them without a lock, and one of those may be
// part way through when this runs. They are left as they were, which is
// still right for what such a reader asks, and cost no more than the arrays
// that replaced them, since each is half the size of the next.
static bool make_room(elf::ModuleSet &set) {
  if (set.count < set.capacity)
    return true;

  const size_t capacity = set.capacity * 2;
  auto *modules =
      static_cast<elf::Module *>(malloc(capacity * sizeof(elf::Module)));
  auto *mappings = static_cast<elf::MappedModule *>(
      malloc(capacity * sizeof(elf::MappedModule)));
  auto *tls_offsets =
      static_cast<intptr_t *>(malloc(capacity * sizeof(intptr_t)));
  auto *references = static_cast<size_t *>(malloc(capacity * sizeof(size_t)));
  if (modules == nullptr || mappings == nullptr || tls_offsets == nullptr ||
      references == nullptr) {
    free(modules);
    free(mappings);
    free(tls_offsets);
    free(references);
    return false;
  }

  for (size_t i = 0; i < set.count; ++i) {
    modules[i] = set.modules[i];
    mappings[i] = set.mappings[i];
    tls_offsets[i] = set.tls_offsets[i];
    references[i] = set.references[i];
  }

  __atomic_store_n(&set.modules, modules, __ATOMIC_RELEASE);
  __atomic_store_n(&set.mappings, mappings, __ATOMIC_RELEASE);
  __atomic_store_n(&set.tls_offsets, tls_offsets, __ATOMIC_RELEASE);
  set.references = references;
  set.capacity = capacity;
  return true;
}

namespace {

// Holds the write lock for as long as the module set is being changed, and no
// longer: the initialisers of what was opened run after it is let go.
class WriteGuard {
public:
  WriteGuard() { dl::dl_write_lock.lock(); }
  ~WriteGuard() { release(); }
  void release() {
    if (held_)
      dl::dl_write_lock.unlock();
    held_ = false;
  }

private:
  bool held_ = true;
};

enum class Resolved { Missing, Existing, Loaded, NoMemory };

} // namespace

// Puts a module that was just mapped at the end of the set, in `ns`.
static void append_module(elf::ModuleSet &set, const elf::LoadedModule &loaded,
                          Namespace *ns) {
  const size_t at = set.count;
  set.modules[at] = loaded.module;
  set.mappings[at] = loaded.mapping;
  set.mappings[at].ns = ns;
  // Nothing loaded now has a place in the block each thread already has, so
  // there is no offset from a thread pointer to record. Each thread takes a
  // block of its own for it, the first time it asks.
  set.tls_offsets[at] = 0;
  set.references[at] = 1;
  elf::set_module_count(set, at + 1);
}

// Initialises again a module that was closed but could not be unmapped, now
// that something wants it.
static void revive(elf::ModuleSet &set, size_t index) {
  if (!set.mappings[index].finalised)
    return;
  set.mappings[index].finalised = false;
  dl::run_initialisers(set.modules[index]);
}

// Gives the modules from `first` on that were given a place in the static block
// their initial values there, in every thread. False where the threads cannot
// be listed, and then nothing has been changed.
static bool fill_static_tls(elf::ModuleSet &set, size_t first) {
  bool any = false;
  bool any_values = false;
  for (size_t i = first; i < set.count; ++i) {
    if (set.tls_offsets[i] == 0)
      continue;
    any = true;
    any_values = any_values || set.modules[i].tls()->p_filesz != 0;
  }
  if (!any)
    return true;
  // This thread is called first, and marks the modules for those created
  // later. The others only copy.
  auto fill = [](long modules, long from, long marker) -> ErrorOr<int> {
    auto &to_fill = *reinterpret_cast<elf::ModuleSet *>(modules);
    const size_t start = static_cast<size_t>(from);
    const uintptr_t self = elf::thread_pointer();
    if (self == static_cast<uintptr_t>(marker))
      for (size_t i = start; i < to_fill.count; ++i)
        if (to_fill.tls_offsets[i] != 0)
          __atomic_store_n(&to_fill.mappings[i].static_tls, true,
                           __ATOMIC_RELEASE);
    elf::copy_static_tls(to_fill, start, self);
    return 0;
  };
  const long set_address = reinterpret_cast<long>(&set);
  const long start = static_cast<long>(first);
  const long self = static_cast<long>(elf::thread_pointer());
  // The room is zero already, so only values have to be written.
  if (!any_values)
    return fill(set_address, start, self).has_value();
  return ::LIBC_NAMESPACE::internal::setxid(fill, set_address, start, self)
      .has_value();
}

// Finds a loaded module in the namespaces that `ns` is linked to, where the
// link lets it through. A path stands for the file it leads to, wherever `ns`
// may load files from: what is asked for is there already. Android's programs
// open the system's libraries by path like this.
static bool find_loaded_in_links(const elf::ModuleSet &set, const Namespace &ns,
                                 const char *name, const char *library_path,
                                 elf::SystemPaths *system_paths,
                                 size_t &found) {
  if (cpp::string_view(name).contains('/')) {
    // find_loaded has compared everything that `ns` sees without a link.
    bool restricted = ns.isolated;
    for (const Namespace *from = &ns; from != nullptr; from = from->shared_from)
      restricted = restricted || from->links != nullptr;
    if (!restricted)
      return false;
    struct stat file;
    if (!linux_syscalls::newfstatat(AT_FDCWD, name, &file, 0) ||
        (file.st_mode & S_IFMT) != S_IFREG)
      return false;
    for (size_t i = 0; i < set.count; ++i) {
      const char *soname = set.modules[i].soname();
      if (soname != nullptr &&
          dl::namespace_provides(&ns, owner_of(set, i), soname) &&
          is_file(set, i, file.st_dev, file.st_ino)) {
        found = i;
        return true;
      }
    }
    return false;
  }
  for (const Namespace *from = &ns; from != nullptr; from = from->shared_from)
    for (const NamespaceLink *link = from->links; link != nullptr;
         link = link->next)
      if (link_allows(*link, name) &&
          find_loaded(set, *link->target, name, nullptr, nullptr, library_path,
                      system_paths, found))
        return true;
  return false;
}

// Finds the library `name` for something in `ns`, loading it if it is not
// there. It is looked for in the namespace first, loaded or not, and only
// then in the namespaces that this one is linked to for that name.
static Resolved resolve(elf::ModuleSet &set, Namespace *ns, const char *name,
                        const elf::Requester *requester,
                        const char *library_origin, const char *library_path,
                        elf::SystemPaths *system_paths, size_t &index,
                        Loading &loading) {
  // dlopen_in has looked for an open file already.
  if (!loading.from_descriptor() &&
      find_loaded(set, *ns, name, requester, library_origin, library_path,
                  system_paths, index))
    return Resolved::Existing;
  const bool slash = cpp::string_view(name).contains('/');
  if (slash && !loading.from_descriptor() &&
      find_loaded_in_links(set, *ns, name, library_path, system_paths, index))
    return Resolved::Existing;
  if (!make_room(set))
    return Resolved::NoMemory;
  auto loaded =
      find_and_load_in(*ns, name, requester, library_origin, library_path,
                       system_paths, set.page_size, loading);
  if (loaded.has_value()) {
    index = set.count;
    append_module(set, loaded.value(), ns);
    return Resolved::Loaded;
  }

  if (slash)
    return Resolved::Missing;
  for (const Namespace *from = ns; from != nullptr; from = from->shared_from) {
    for (const NamespaceLink *link = from->links; link != nullptr;
         link = link->next) {
      if (!link_allows(*link, name))
        continue;
      Namespace *target = link->target;
      if (find_loaded(set, *target, name, nullptr, nullptr, library_path,
                      system_paths, index))
        return Resolved::Existing;
      if (!make_room(set))
        return Resolved::NoMemory;
      auto other =
          find_and_load_in(*target, name, nullptr, nullptr, library_path,
                           system_paths, set.page_size, loading);
      if (other.has_value()) {
        index = set.count;
        append_module(set, other.value(), target);
        return Resolved::Loaded;
      }
    }
  }
  return Resolved::Missing;
}

namespace internal {

void *dlopen_in(const char *path, int mode, ElfW(Addr) caller, Namespace *ns,
                const OpenExtras *extra) {
  // A statically linked program has no module set at all: the record is
  // weak and nothing defines it, so the pointer is null rather than a set
  // that says it is not linked.
  elf::ModuleSet *modules = elf::process_modules();
  cpp::lock_guard lock(dl::dl_mutex);
  dl::clear_error();

  // Without a loader there is no module set to add to, and nothing the caller
  // opened could be linked against the program.
  if (modules == nullptr || !modules->linked) {
    dl::set_error("dlopen is only available in a dynamically linked process");
    return nullptr;
  }
  elf::ModuleSet &set = *modules;
  // A null path asks for a handle to the main program.
  if (path == nullptr)
    return dl::handle_for(0);
#ifdef __ANDROID__
  // The Android loader has this name. Here its interface is part of libc.
  if (same_name(path, "ld-android.so"))
    path = "libc.so";
#endif

  bool caller_known = false;
  size_t caller_index = 0;
  for (size_t i = 0; i < set.count; ++i) {
    if (set.modules[i].contains(caller)) {
      caller_known = true;
      caller_index = i;
      break;
    }
  }

  // Unless it was asked for, the namespace is the caller's, or the anonymous
  // one where the caller is not a module this loaded.
  if (ns == nullptr)
    ns = namespace_of_address(caller, true);
  ns = canonical(ns);
  // The run path that applies is the one belonging to whatever called, which
  // only means something in the namespace that is its own.
  if (caller_known && owner_of(set, caller_index) != ns)
    caller_known = false;

  const char *library_path =
      elf::library_path_from(reinterpret_cast<char **>(environ));
  elf::SystemPaths system_paths;

  // The executable, which is always the first module, takes its run path
  // against the file it really is, as it did when the process started.
  char executable_path[elf::MAX_EXECUTABLE_PATH];
  const char *executable_origin = elf::executable_origin(
      set.modules[0].name(), executable_path, sizeof(executable_path));
  const elf::Requester caller_requester{set.modules, set.mappings, caller_index,
                                        executable_origin};
  const elf::Requester *asking = caller_known ? &caller_requester : nullptr;

  size_t existing = 0;
  // The path of an open file is only a label for it. A plain name is more than
  // that, as in bionic: a library that is loaded under it is the one meant.
  const bool open_file = extra != nullptr && extra->library_fd >= 0;
  const bool labelled = open_file && cpp::string_view(path).contains('/');
  if ((!labelled && find_loaded(set, *ns, path, asking, executable_origin,
                                library_path, &system_paths, existing)) ||
      (open_file && find_open_file(set, *ns, extra->library_fd,
                                   extra->library_fd_offset, existing))) {
    if ((mode & RTLD_GLOBAL) != 0) {
      elf::make_global(set, existing);
      set.mappings[existing].opened_global = true;
    }
    if ((mode & RTLD_NODELETE) != 0)
      set.mappings[existing].nodelete = true;
    ++set.references[existing];
    revive(set, existing);
    return dl::handle_for(existing);
  }

  // RTLD_NOLOAD asks only for an object that is in the process already.
  if ((mode & RTLD_NOLOAD) != 0) {
    if (!labelled && find_loaded_in_links(set, *ns, path, library_path,
                                          &system_paths, existing)) {
      if ((mode & RTLD_GLOBAL) != 0) {
        elf::make_global(set, existing);
        set.mappings[existing].opened_global = true;
      }
      if ((mode & RTLD_NODELETE) != 0)
        set.mappings[existing].nodelete = true;
      ++set.references[existing];
      revive(set, existing);
      return dl::handle_for(existing);
    }
#ifdef __ANDROID__
    // Android programs print dlerror() after this fails without a check.
    dl::set_error(path, "the shared object is not loaded");
#endif
    return nullptr;
  }

  WriteGuard write;
  if (!make_room(set)) {
    dl::set_error("cannot make room for another shared object");
    return nullptr;
  }

  link::announce_link_maps(r_debug::RT_ADD);

  const size_t first = set.count;
  size_t handle_index = 0;
  Loading loading;
  loading.extra = extra;
  const Resolved top =
      resolve(set, ns, path, asking, executable_origin, library_path,
              &system_paths, handle_index, loading);
  if (top == Resolved::Existing) {
    // Found in a namespace this one is linked to, which is where it stays.
    if ((mode & RTLD_GLOBAL) != 0) {
      elf::make_global(set, handle_index);
      set.mappings[handle_index].opened_global = true;
    }
    if ((mode & RTLD_NODELETE) != 0)
      set.mappings[handle_index].nodelete = true;
    ++set.references[handle_index];
    link::announce_link_maps(r_debug::RT_CONSISTENT);
    write.release();
    revive(set, handle_index);
    return dl::handle_for(handle_index);
  }
  if (top != Resolved::Loaded) {
    link::announce_link_maps(r_debug::RT_CONSISTENT);
    dl::set_error(path, ns->isolated
                            ? "cannot open shared object file in this namespace"
                            : "cannot open shared object file");
    return nullptr;
  }

  set.mappings[handle_index].loaded_by =
      caller_known ? static_cast<uint32_t>(caller_index) : 0;

  // What the object was linked against has to be there too, and so does what
  // that was linked against, each found as the namespace of what needs it
  // finds it. Anything already loaded is left where it is and simply
  // referred to again.
  bool failed = false;
  const char *missing = nullptr;
  for (size_t i = first; i < set.count && !failed; ++i) {
    const elf::Module module = set.modules[i];
    Namespace *home = owner_of(set, i);
    module.for_each_needed([&](const char *name) {
      if (failed || elf::is_glibc_interpreter(name))
        return;
      size_t found = 0;
      const elf::Requester requester{set.modules, set.mappings, i,
                                     executable_origin};
      const Resolved result =
          resolve(set, home, name, &requester, executable_origin, library_path,
                  &system_paths, found, loading);
      if (result == Resolved::Loaded)
        set.mappings[found].loaded_by = static_cast<uint32_t>(i);
      // It may have been opened by a path, and be wanted by its file name.
      if (result == Resolved::Existing)
        set.modules[found].found_as(name);
      if (result == Resolved::Missing || result == Resolved::NoMemory) {
        failed = true;
        missing = name;
      }
    });
  }

  // Without RTLD_GLOBAL what was opened, and what it brought in, stays out of
  // the scope that lookups through RTLD_DEFAULT and later objects use.
  for (size_t i = first; i < set.count; ++i) {
    set.mappings[i].local = (mode & RTLD_GLOBAL) == 0;
    set.mappings[i].opened_by = static_cast<uint32_t>(handle_index);
    set.mappings[i].opened_global =
        i == handle_index && (mode & RTLD_GLOBAL) != 0;
    // Only what was asked for by name is kept by the mode; what the object
    // says of itself holds for whatever loaded it.
    set.mappings[i].nodelete =
        (i == handle_index && (mode & RTLD_NODELETE) != 0) ||
        (set.modules[i].dynamic().value(DT_FLAGS_1).value_or(0) &
         DF_1_NODELETE) != 0;
  }

  // Where one of the objects has its thread locals at fixed offsets, all of
  // them are placed so, as it may be using another's. Such an object is never
  // unloaded, so its place is not given out again.
  bool wants_static_tls = false;
  for (size_t i = first; i < set.count; ++i)
    wants_static_tls =
        wants_static_tls || elf::needs_static_tls(set.modules[i]);
  if (wants_static_tls && !failed) {
    elf::place_static_tls(set, first);
    for (size_t i = first; i < set.count; ++i)
      if (set.tls_offsets[i] != 0)
        set.mappings[i].nodelete = true;
  }

  // Bind against everything now loaded, the new objects included, so they can
  // refer to themselves and to each other as well as to what was there.
  // Under RTLD_LAZY a call nothing loaded defines yet is bound when first
  // made, by which time something opened since may define it.
#ifdef __ANDROID__
  // Android binds everything at once whatever the mode says.
  const bool lazy = false;
#else
  const bool lazy = (mode & (RTLD_LAZY | RTLD_NOW)) == RTLD_LAZY;
#endif
  elf::BindResult result;
  if (!failed) {
    elf::SearchOrder order(set.modules, set.count);
    order.set_tls_offsets(set.tls_offsets);
    order.set_static_tls(set.static_count, dl::dynamic_tls_descriptor());
    bool *hidden = static_cast<bool *>(__builtin_alloca(set.count));
    order.set_hidden(hidden);
#ifdef __ANDROID__
    // What is being opened now joins the global group only for later objects.
    bool *front = static_cast<bool *>(__builtin_alloca(set.count));
    for (size_t i = 0; i < set.count; ++i)
      front[i] =
          i < first ? elf::in_global_group(set, i) : elf::always_global(set, i);
    order.set_front(front);
#endif
    // Dependencies come after what needs them, and are bound first because a
    // resolver runs their code.
    for (size_t i = set.count; i-- > first;) {
      // A symbol is looked up in everything that was opened, starting at the
      // object that was asked for, so a dependency binds to its definition of
      // something both define. An object in another namespace starts at itself.
      elf::hide_from(set, elf::scope_root(set, i), hidden);
      const bool defer = lazy && dl::can_bind_lazily(set.modules[i]);
      const elf::BindResult one =
          elf::bind_module(set.modules[i], i, order, defer);
      if (one.deferred != 0)
        dl::enable_lazy_binding(set.modules[i]);
      result.bound += one.bound;
      result.unresolved += one.unresolved;
      if (result.missing == nullptr) {
        result.missing = one.missing;
        result.no_static_tls = one.no_static_tls;
      }
    }
  }

  // What was only written while relocating is made read-only, and shared
  // through the file where that was asked for.
  bool unshared = false;
  if (!failed && result.unresolved == 0) {
    off_t offset = 0;
    for (size_t i = first; i < set.count && !unshared; ++i) {
      const elf::Module &module = set.modules[i];
      unshared = !elf::protect_relro(module.phdrs(), module.phnum(),
                                     module.load_bias(), set.page_size);
      if (unshared || extra == nullptr || extra->relro_fd < 0)
        continue;
      auto share = extra->write_relro ? elf::write_relro : elf::use_relro;
      unshared = !share(module.phdrs(), module.phnum(), module.load_bias(),
                        set.page_size, extra->relro_fd, offset);
    }
  }

  const bool bound = !failed && !unshared && result.unresolved == 0;
  const bool no_threads = bound && !fill_static_tls(set, first);

  if (!bound || no_threads) {
    // The names are in the objects, so copy them before those are unmapped.
    if (missing != nullptr)
      dl::set_error(missing,
                    "cannot open a shared object it was linked against");
    else if (result.missing != nullptr)
      dl::set_error(result.missing,
                    result.no_static_tls
                        ? "cannot allocate memory in static TLS block"
                        : "undefined symbol");
    else if (no_threads)
      dl::set_error("cannot list the threads to give them thread locals");
    else
      dl::set_error(unshared ? "cannot protect or share relocated data"
                             : "shared object has undefined symbols");
    for (size_t i = set.count; i > first; --i)
      elf::unmap_module(set.mappings[i - 1]);
    elf::set_module_count(set, first);
    ++set.generation;
    link::announce_link_maps(r_debug::RT_CONSISTENT);
    return nullptr;
  }

  // Its dependencies may have been loaded already, and be local until now.
  if ((mode & RTLD_GLOBAL) != 0)
    elf::make_global(set, handle_index);

  // A thread may still hold a block for a module that used to be at one of
  // these indices. Stamping them with the generation this reaches is what
  // tells it that block is not for what is there now.
  ++set.generation;
  for (size_t i = first; i < set.count; ++i)
    set.mappings[i].generation = set.generation;

  // A debugger reads the new modules' symbols here, before their
  // constructors run.
  for (size_t i = first; i < set.count; ++i)
    link::add_link_map(set, i, _r_debug);
  link::announce_link_maps(r_debug::RT_CONSISTENT);
  write.release();

  // One of the initialisers may open another library, which is initialised by
  // that call and not again here.
  const size_t last = set.count;

  // Dependencies are initialised before what needs them. More new modules than
  // the order can hold at once, which nothing opens, are run backwards, which
  // puts each after those loaded on its behalf.
  for (size_t i = first; i < last; ++i) {
    const elf::Module module = set.modules[i];
    module.for_each_needed([&](const char *name) {
      const size_t needed = elf::scope_internal::find_needed(set, i, name);
      if (needed < first && set.mappings[needed].finalised) {
        ++set.references[needed];
        revive(set, needed);
      }
    });
  }
  constexpr size_t MAX_ORDERED = elf::MAX_PROCESS_MODULES;
  const size_t added = last - first;
  if (added <= MAX_ORDERED) {
    size_t order[MAX_ORDERED];
    bool visited[MAX_ORDERED];
    elf::init_order(set.modules, first, last, order, visited);
    for (size_t i = 0; i < added; ++i)
      dl::run_initialisers(set.modules[order[i]]);
  } else {
    for (size_t i = last; i > first; --i)
      dl::run_initialisers(set.modules[i - 1]);
  }
  // Whatever an initialiser tried and failed at is not this call's failure.
  dl::clear_error();
  return dl::handle_for(handle_index);
}

void *dlopen_impl(const char *path, int mode) {
  return dlopen_in(path, mode,
                   reinterpret_cast<ElfW(Addr)>(__builtin_return_address(0)),
                   nullptr);
}

} // namespace internal

#if defined(__ANDROID__) && defined(LIBC_COPT_PUBLIC_PACKAGING)
// Default visibility: a hidden reference would take the entrypoint out of the
// shared library's exports, and the Android libdl calls it there.
extern "C" [[gnu::visibility("default")]] void *
__loader_dlopen(const char *, int, const void *);

// Some programs find the interface of the loader by following this call.
LLVM_LIBC_FUNCTION(void *, dlopen, (const char *path, int mode)) {
  void *handle = __loader_dlopen(path, mode, __builtin_return_address(0));
  // Keep it a call rather than a jump.
  asm volatile("" : "+r"(handle));
  return handle;
}
#else
LLVM_LIBC_FUNCTION(void *, dlopen, (const char *path, int mode)) {
  return internal::dlopen_in(
      path, mode, reinterpret_cast<ElfW(Addr)>(__builtin_return_address(0)),
      nullptr);
}
#endif

} // namespace LIBC_NAMESPACE_DECL
