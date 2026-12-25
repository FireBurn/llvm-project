//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of a Linux thread class.
///
//===----------------------------------------------------------------------===//

#include "src/__support/threads/thread.h"
#include "config/app.h"
#include "src/__support/CPP/atomic.h"
#include "src/__support/CPP/new.h"
#include "src/__support/CPP/optional.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/CPP/stringstream.h"
#include "src/__support/OSUtil/linux/sigmask.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/clone.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/close.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/exit.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/getpid.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/mprotect.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/munmap.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/open.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/read.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sched_getparam.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sched_getscheduler.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sched_setparam.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/sched_setscheduler.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/tgkill.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/timer_delete.h"
#include "src/__support/OSUtil/linux/syscall_wrappers/write.h"
#include "src/__support/OSUtil/syscall.h" // For syscall functions.
#include "src/__support/common.h"
#include "src/__support/elf/dynamic_blocks.h"
#include "src/__support/elf/passive_abi.h"
#include "src/__support/elf/static_tls.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/config.h"
#include "src/__support/threads/cancel.h"
#include "src/__support/threads/linux/futex_utils.h" // For FutexWordType
#include "src/__support/threads/linux/futex_word.h"
#include "src/__support/threads/linux/setxid.h"
#include "src/__support/threads/linux/shadow_call_stack.h"
#include "src/__support/threads/linux/stack_size.h"
#include "src/__support/threads/robust_list.h"
#include "src/__support/threads/thread_attributes.h"
#include "src/__support/time/linux/cpu_clock.h"
#include "src/sys/single_threaded/__libc_single_threaded.h"

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/sched_macros.h" // For CLONE_* flags.
#include "hdr/stdint_proxy.h"
#include "hdr/sys_mman_macros.h" // For PROT_* and MAP_* definitions.
#include <linux/param.h>         // For EXEC_PAGESIZE.
#include <linux/prctl.h>         // For PR_SET_NAME
#include <sys/syscall.h>         // For syscall numbers.

namespace LIBC_NAMESPACE_DECL {

namespace internal {
RawMutex thread_creation_lock;
} // namespace internal

static constexpr size_t NAME_SIZE_MAX = 16; // Includes the null terminator
static constexpr unsigned CLONE_SYSCALL_FLAGS =
    CLONE_VM        // Share the memory space with the parent.
    | CLONE_FS      // Share the file system with the parent.
    | CLONE_FILES   // Share the files with the parent.
    | CLONE_SIGHAND // Share the signal handlers with the parent.
    | CLONE_THREAD  // Same thread group as the parent.
    | CLONE_SYSVSEM // Share a single list of System V semaphore adjustment
                    // values
    | CLONE_PARENT_SETTID  // Set child thread ID in |ptid| of the parent.
    | CLONE_CHILD_CLEARTID // Let the kernel clear the tid address
                           // wake the joining thread.
    | CLONE_SETTLS;        // Setup the thread pointer of the new thread.

static constexpr ErrorOr<size_t> add_no_overflow(size_t lhs, size_t rhs) {
  if (lhs > SIZE_MAX - rhs)
    return Error{EINVAL};
  if (rhs > SIZE_MAX - lhs)
    return Error{EINVAL};
  return lhs + rhs;
}

static constexpr ErrorOr<size_t> round_to_page(size_t v) {
  auto vp_or_err = add_no_overflow(v, EXEC_PAGESIZE - 1);
  if (!vp_or_err)
    return vp_or_err;

  return vp_or_err.value() & -EXEC_PAGESIZE;
}

LIBC_INLINE ErrorOr<void *> alloc_stack(size_t stacksize, size_t guardsize) {

  // Guard needs to be mapped with PROT_NONE
  int prot = guardsize ? PROT_NONE : PROT_READ | PROT_WRITE;
  auto size_or_err = add_no_overflow(stacksize, guardsize);
  if (!size_or_err)
    return Error{int(size_or_err.error())};
  size_t size = size_or_err.value();

  // TODO: Maybe add MAP_STACK? Currently unimplemented on linux but helps
  // future-proof.
  ErrorOr<void *> mmap_result =
      linux_syscalls::mmap(nullptr, size, prot,
                           MAP_ANONYMOUS | MAP_PRIVATE, // Process private.
                           -1, // Not backed by any file
                           0   // No offset
      );
  if (!mmap_result.has_value())
    return mmap_result;

  char *stack = static_cast<char *>(mmap_result.value()) + guardsize;

  if (guardsize) {
    // Give read/write permissions to actual stack.
    // TODO: We are assuming stack growsdown here.
    auto result =
        linux_syscalls::mprotect(stack, stacksize, PROT_READ | PROT_WRITE);

    if (!result)
      return Error{result.error()};
  }
  return stack;
}

// This must always be inlined as we may be freeing the calling threads stack in
// which case a normal return from the top the stack would cause an invalid
// memory read.
[[gnu::always_inline]] LIBC_INLINE void
free_stack(void *stack, size_t stacksize, size_t guardsize) {
  uintptr_t stackaddr = reinterpret_cast<uintptr_t>(stack);
  stackaddr -= guardsize;
  stack = reinterpret_cast<void *>(stackaddr);
  linux_syscalls::munmap(stack, stacksize + guardsize);
}

struct Thread;

// We align the start args to 16-byte boundary as we adjust the allocated
// stack memory with its size. We want the adjusted address to be at a
// 16-byte boundary to satisfy the x86_64 and aarch64 ABI requirements.
// If different architecture in future requires higher alignment, then we
// can add a platform specific alignment spec.
struct alignas(STACK_ALIGNMENT) StartArgs {
  ThreadAttributes *thread_attrib;
  ThreadRunner runner;
  void *arg;
};

// This must always be inlined as we may be freeing the calling threads stack in
// which case a normal return from the top the stack would cause an invalid
// memory read.
[[gnu::always_inline]] LIBC_INLINE void
cleanup_thread_resources(ThreadAttributes *attrib) {
  // Cleanup the TLS before the stack as the TLS information is stored on
  // the stack.
  cleanup_tls(attrib->tls, attrib->tls_size);
  if (attrib->owned_stack)
    free_stack(attrib->stack, attrib->stacksize, attrib->guardsize);
}

// Enum values used for controlling thread startup. The underlying type is
// uint8_t so that the values can be passed to Futex::store_and_notify_all.
enum class ClearTidState : uint8_t {
  EXITED = 0, // Set by the kernel when the thread exits.
  WAITING,    // Waiting for additional initialization.
  RUNNING,    // Initialization complete or not needed.
  ABORT,      // Initialization failed.
};

// Detached threads which have finished but whose stacks are still to be given
// back. They are linked through `joiner`, which nothing reads once a thread is
// detached, and the list takes no lock so that a fork cannot leave one held.
static cpp::Atomic<ThreadAttributes *> unreaped(nullptr);

static void push_unreaped(ThreadAttributes *attrib) {
  ThreadAttributes *head = unreaped.load(cpp::MemoryOrder::RELAXED);
  do {
    attrib->joiner.store(head, cpp::MemoryOrder::RELAXED);
  } while (!unreaped.compare_exchange_strong(
      head, attrib, cpp::MemoryOrder::RELEASE, cpp::MemoryOrder::RELAXED));
}

static void reap_detached_threads() {
  ThreadAttributes *list =
      unreaped.exchange(nullptr, cpp::MemoryOrder::ACQUIRE);
  while (list != nullptr) {
    ThreadAttributes *next = list->joiner.load(cpp::MemoryOrder::RELAXED);
    auto *clear_tid = reinterpret_cast<Futex *>(list->platform_data);
    if (clear_tid->load(cpp::MemoryOrder::ACQUIRE) == 0)
      cleanup_thread_resources(list);
    else
      push_unreaped(list);
    list = next;
  }
}

void internal::free_threads_after_fork() {
  // None of them is in the child, so nothing uses their stacks any more.
  ThreadAttributes *list =
      unreaped.exchange(nullptr, cpp::MemoryOrder::RELAXED);
  while (list != nullptr) {
    ThreadAttributes *next = list->joiner.load(cpp::MemoryOrder::RELAXED);
    cleanup_thread_resources(list);
    list = next;
  }
}

static int start_thread(void *arg) {
  auto *start_args = reinterpret_cast<StartArgs *>(arg);
  auto *attrib = start_args->thread_attrib;
  auto *clear_tid = static_cast<Futex *>(attrib->platform_data);
  robust::init_list(attrib);

  // If explicit scheduling parameters were requested, wait for the parent to
  // apply them via setschedparam. If setschedparam fails, the parent signals
  // ABORT, and the child exits immediately without running user code.
  FutexWordType state;
  while ((state = clear_tid->load(cpp::MemoryOrder::ACQUIRE)) ==
         static_cast<FutexWordType>(ClearTidState::WAITING))
    clear_tid->wait(state, cpp::nullopt, /*is_shared=*/false);
  if (state == static_cast<FutexWordType>(ClearTidState::ABORT))
    linux_syscalls::exit(0);

  // Before anything which might keep its return address there runs.
  attrib->shadow_call_stack = scs::install(/*fresh=*/true);

  if (attrib->style == ThreadStyle::POSIX) {
    ThreadReturnValue retval = start_args->runner.posix_runner(start_args->arg);
    thread_exit(retval, ThreadStyle::POSIX);
  } else {
    ThreadReturnValue retval = start_args->runner.stdc_runner(start_args->arg);
    thread_exit(retval, ThreadStyle::STDC);
  }
  return 0;
}

int Thread::run(ThreadStyle style, ThreadRunner runner, void *arg, void *stack,
                size_t stacksize, size_t guardsize, bool detached,
                cpp::optional<SchedParameters> sched_params) {
  reap_detached_threads();
  bool owned_stack = false;
  if (stack == nullptr) {
    if (stacksize == 0)
      stacksize = default_stacksize();
    // Roundup stacksize/guardsize to page size.
    // TODO: Should be also add sizeof(ThreadAttribute) and other internal
    //       meta data?
    auto round_or_err = round_to_page(guardsize);
    if (!round_or_err)
      return round_or_err.error();
    guardsize = round_or_err.value();

    round_or_err = round_to_page(stacksize);
    if (!round_or_err)
      return round_or_err.error();

    stacksize = round_or_err.value();
    auto alloc = alloc_stack(stacksize, guardsize);
    if (!alloc)
      return alloc.error();
    else
      stack = alloc.value();
    owned_stack = true;
  } else {
    // The user is responsible for setting up the stack guard (or not) for the
    // provided stack.
    guardsize = 0;
  }

  // Validate that stack/stacksize are validly aligned.
  uintptr_t stackaddr = reinterpret_cast<uintptr_t>(stack);
  if ((stackaddr % STACK_ALIGNMENT != 0) ||
      ((stackaddr + stacksize) % STACK_ALIGNMENT != 0)) {
    if (owned_stack)
      free_stack(stack, stacksize, guardsize);
    return EINVAL;
  }

  TLSDescriptor tls;
  init_tls(tls);
#ifdef LIBC_TARGET_ARCH_IS_X86_64
  // A function compiled with a stack protector can return on another thread
  // than it was entered on when a fiber library moves a stack, so every thread
  // carries the one guard of the process.
  get_tcb(tls.tp)->stack_guard = get_tcb()->stack_guard;
#endif

  // When the new thread is spawned by the kernel, the new thread gets the
  // stack we pass to the clone syscall. Thread initialization structures
  // (StartArgs, ThreadAttributes, and the clear_tid Futex) are allocated on
  // the new thread's stack memory so their lifetime is managed with the stack
  // without requiring heap allocation. A pointer to StartArgs is passed
  // directly to start_thread via the clone syscall wrapper's argument.

  static constexpr size_t INTERNAL_STACK_DATA_SIZE =
      sizeof(StartArgs) + sizeof(ThreadAttributes) + sizeof(Futex);

  // This is pretty arbitrary, but at the moment we don't adjust user provided
  // stacksize (or default) to account for this data as its assumed minimal. If
  // this assert starts failing we probably should. Likewise if we can't bound
  // this we may overflow when we subtract it from the top of the stack.
  static_assert(INTERNAL_STACK_DATA_SIZE < EXEC_PAGESIZE);

  // TODO: We are assuming stack growsdown here.
  auto adjusted_stack_or_err =
      add_no_overflow(reinterpret_cast<uintptr_t>(stack), stacksize);
  if (!adjusted_stack_or_err) {
    cleanup_tls(tls.addr, tls.size);
    if (owned_stack)
      free_stack(stack, stacksize, guardsize);
    return adjusted_stack_or_err.error();
  }

  uintptr_t adjusted_stack =
      adjusted_stack_or_err.value() - INTERNAL_STACK_DATA_SIZE;
  adjusted_stack &= ~(uintptr_t(STACK_ALIGNMENT) - 1);

  auto *start_args = reinterpret_cast<StartArgs *>(adjusted_stack);

  // The stack may be the caller's, with anything in it.
  attrib = new (reinterpret_cast<void *>(adjusted_stack + sizeof(StartArgs)))
      ThreadAttributes();
  attrib->style = style;
  attrib->detach_state =
      uint32_t(detached ? DetachState::DETACHED : DetachState::JOINABLE);
  attrib->stack = stack;
  attrib->stacksize = stacksize;
  attrib->guardsize = guardsize;
  attrib->owned_stack = owned_stack;
  attrib->tls = tls.addr;
  attrib->tls_size = tls.size;

  auto *clear_tid = reinterpret_cast<Futex *>(
      adjusted_stack + sizeof(StartArgs) + sizeof(ThreadAttributes));
  clear_tid->set(static_cast<FutexWordType>(
      sched_params ? ClearTidState::WAITING : ClearTidState::RUNNING));
  attrib->platform_data = clear_tid;

  get_tcb(tls.tp)->attrib = attrib;

  start_args->thread_attrib = attrib;
  start_args->runner = runner;
  start_args->arg = arg;

  __libc_single_threaded = 0;

  internal::thread_creation_lock.lock();
  // dlopen holds the lock while it does the same for the threads there are.
  if (const elf::ModuleSet *modules = elf::process_modules();
      modules != nullptr && modules->linked)
    elf::copy_static_tls(*modules, modules->static_count, tls.tp);
  auto clone_result = linux_syscalls::clone(
      start_thread, reinterpret_cast<void *>(adjusted_stack),
      CLONE_SYSCALL_FLAGS, start_args, &attrib->tid,
      reinterpret_cast<void *>(tls.tp),
      reinterpret_cast<pid_t *>(&clear_tid->val));
  internal::thread_creation_lock.unlock();

  if (!clone_result.has_value()) {
    cleanup_thread_resources(attrib);
    attrib = nullptr;
    return clone_result.error();
  }

  if (!sched_params)
    return 0;

  // Linux clone does not accept scheduling parameters directly, so we must
  // apply them after thread creation. If setschedparam fails, signal the child
  // to abort, wait for it to exit, and clean up its resources.
  int sched_result = setschedparam(*sched_params);
  ClearTidState state =
      sched_result != 0 ? ClearTidState::ABORT : ClearTidState::RUNNING;
  // The child may exit (and free the memory holding clear_tid) as soon as it
  // sees the new value, so use a store-and-notify operation to avoid spurious
  // wakeups.
  clear_tid->store_and_notify_all(static_cast<uint8_t>(state),
                                  /*is_shared=*/false);

  if (sched_result != 0) {
    wait();
    cleanup_thread_resources(attrib);
    attrib = nullptr;
  }
  return sched_result;
}

// Take the exclusive right to join |attrib|, or return the error which stops
// the caller from taking it.
static int claim_joiner(ThreadAttributes *attrib) {
  if (current_thread().attrib == nullptr)
    return 0;

  // Reject self join.
  if (current_thread().attrib == attrib)
    return EDEADLK;

  // Do a best-effort check of concurrent/repeated join.
  // This cmpxchg establishes exclusive joiner role by setting the joiner
  // field iff there is no previous joiner
  ThreadAttributes *expected = nullptr;
  if (!attrib->joiner.compare_exchange_strong(expected, current_thread().attrib,
                                              cpp::MemoryOrder::ACQ_REL))
    return EINVAL;

  // Reject mutual join.
  if (current_thread().attrib->joiner.load(cpp::MemoryOrder::ACQUIRE) ==
      attrib) {
    attrib->joiner.store(nullptr, cpp::MemoryOrder::RELEASE);
    return EDEADLK;
  }

  return 0;
}

// Collect what a finished thread left behind: its return value goes to the
// joiner and the stack and TLS it held go back.
[[gnu::always_inline]] LIBC_INLINE void
collect_finished_thread(ThreadAttributes *attrib, ThreadReturnValue &retval) {
  if (attrib->style == ThreadStyle::POSIX)
    retval.posix_retval = attrib->retval.posix_retval;
  else
    retval.stdc_retval = attrib->retval.stdc_retval;

  cleanup_thread_resources(attrib);
}

int Thread::join(ThreadReturnValue &retval) {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  // Joining waits without limit, so POSIX has it be a cancellation point.
  internal::cancel_point();
  if (int err = claim_joiner(attrib); err != 0)
    return err;

  // A joiner that stops here has to give up the role first, or nothing could
  // ever join the thread afterwards.
  while (true) {
    internal::CancellableCall in_call;
    if (internal::cancel_pending()) {
      attrib->joiner.store(nullptr, cpp::MemoryOrder::RELEASE);
      internal::cancel_point();
    }
    if (!wait_once())
      break;
  }

  collect_finished_thread(attrib, retval);

  return 0;
}

int Thread::try_join(ThreadReturnValue &retval) {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  if (int err = claim_joiner(attrib); err != 0)
    return err;

  // Nothing here waits, so unlike join this is not a cancellation point. A
  // thread that has not finished is left as it was found, joinable and
  // unclaimed.
  auto *clear_tid = reinterpret_cast<Futex *>(attrib->platform_data);
  if (clear_tid->load() != 0) {
    attrib->joiner.store(nullptr, cpp::MemoryOrder::RELEASE);
    return EBUSY;
  }

  collect_finished_thread(attrib, retval);

  return 0;
}

int Thread::detach() {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  uint32_t joinable_state = uint32_t(DetachState::JOINABLE);
  if (attrib->detach_state.compare_exchange_strong(
          joinable_state, uint32_t(DetachState::DETACHED))) {
    return int(DetachType::SIMPLE);
  }

  // The resources of a thread that was already detached are freed after it
  // exits, so they must not be freed here as well.
  if (joinable_state == uint32_t(DetachState::DETACHED))
    return EINVAL;

  // If the thread is exiting, then we wait for it to exit and free up
  // resources.
  wait();

  cleanup_thread_resources(attrib);

  return int(DetachType::CLEANUP);
}

void Thread::wait() {
  while (wait_once())
    ;
}

// One turn of the wait, so a caller which has something to do between them
// gets the chance. Returns false once the thread has gone.
bool Thread::wait_once() {
  // The kernel should set the value at the clear tid address to zero.
  // If not, it is a spurious wake and we should continue to wait on
  // the futex.
  auto *clear_tid = static_cast<Futex *>(attrib->platform_data);
  FutexWordType clear_tid_value = clear_tid->load();
  if (clear_tid_value == 0)
    return false;
  // We cannot do a FUTEX_WAIT_PRIVATE here as the kernel does a
  // FUTEX_WAKE and not a FUTEX_WAKE_PRIVATE. A signal ends the wait, as it may
  // be there to say that the caller has been cancelled.
  clear_tid->wait(clear_tid_value, cpp::nullopt, true, FutexSigAction::Exit);
  return true;
}

static constexpr cpp::string_view THREAD_NAME_PATH_PREFIX("/proc/self/task/");
static constexpr size_t THREAD_NAME_PATH_SIZE =
    THREAD_NAME_PATH_PREFIX.size() +
    IntegerToString<int>::buffer_size() + // Size of tid
    1 +                                   // For '/' character
    5; // For the file name "comm" and the nullterminator.

static void construct_thread_name_file_path(cpp::StringStream &stream,
                                            int tid) {
  stream << THREAD_NAME_PATH_PREFIX << tid << '/' << cpp::string_view("comm")
         << cpp::StringStream::ENDS;
}

int Thread::set_name(const cpp::string_view &name) {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  if (name.size() >= NAME_SIZE_MAX)
    return ERANGE;

  if (*this == current_thread()) {
    // If we are setting the name of the current thread, then we can
    // use the syscall to set the name.
    int retval =
        LIBC_NAMESPACE::syscall_impl<int>(SYS_prctl, PR_SET_NAME, name.data());
    if (retval < 0)
      return -retval;
    else
      return 0;
  }

  char path_name_buffer[THREAD_NAME_PATH_SIZE];
  cpp::StringStream path_stream(path_name_buffer);
  construct_thread_name_file_path(path_stream, attrib->tid);
  ErrorOr<int> fd = linux_syscalls::open(path_name_buffer, O_RDWR, 0);
  if (!fd)
    return fd.error();

  auto write_result =
      linux_syscalls::write(fd.value(), name.data(), name.size());
  linux_syscalls::close(fd.value());

  if (!write_result)
    return write_result.error();
  else if (write_result.value() != static_cast<ssize_t>(name.size()))
    return EIO;
  else
    return 0;
}

int Thread::get_name(cpp::StringStream &name) const {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  if (name.bufsize() < NAME_SIZE_MAX)
    return ERANGE;

  char name_buffer[NAME_SIZE_MAX];

  if (*this == current_thread()) {
    // If we are getting the name of the current thread, then we can
    // use the syscall to get the name.
    int retval =
        LIBC_NAMESPACE::syscall_impl<int>(SYS_prctl, PR_GET_NAME, name_buffer);
    if (retval < 0)
      return -retval;
    name << name_buffer << cpp::StringStream::ENDS;
    return 0;
  }

  char path_name_buffer[THREAD_NAME_PATH_SIZE];
  cpp::StringStream path_stream(path_name_buffer);
  construct_thread_name_file_path(path_stream, attrib->tid);
  ErrorOr<int> fd = linux_syscalls::open(path_name_buffer, O_RDONLY, 0);
  if (!fd)
    return fd.error();

  auto read_result =
      linux_syscalls::read(fd.value(), name_buffer, NAME_SIZE_MAX);
  linux_syscalls::close(fd.value());
  if (!read_result)
    return read_result.error();
  int retval = static_cast<int>(read_result.value());
  if (retval == NAME_SIZE_MAX)
    return ERANGE;
  if (name_buffer[retval - 1] == '\n')
    name_buffer[retval - 1] = '\0';
  else
    name_buffer[retval] = '\0';
  name << name_buffer << cpp::StringStream::ENDS;
  return 0;
}

int Thread::setschedparam(SchedParameters params) {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  auto result = linux_syscalls::sched_setscheduler(attrib->tid, params.policy,
                                                   &params.param);
  if (!result.has_value())
    return result.error();
  return 0;
}

int Thread::setschedprio(int prio) {
  // A handle that is not a thread, as the null one of a thread never started.
  if (attrib == nullptr)
    return ESRCH;
  struct sched_param param = {};
  param.sched_priority = prio;
  auto result = linux_syscalls::sched_setparam(attrib->tid, &param);
  if (!result.has_value())
    return result.error();
  return 0;
}

ErrorOr<SchedParameters> Thread::getschedparam() const {
  auto pol_result = linux_syscalls::sched_getscheduler(attrib->tid);
  if (!pol_result.has_value())
    return Error(pol_result.error());

  struct sched_param param;
  auto param_result = linux_syscalls::sched_getparam(attrib->tid, &param);
  if (!param_result.has_value())
    return Error(param_result.error());

  return SchedParameters{pol_result.value(), param};
}

clockid_t Thread::getcpuclockid() const {
  // NB: Once the thread exits, the kernel can reuse its TID, so the clock ID
  // may stop working, or even refer to a different thread. We don't check for
  // that since POSIX.1-2024 considers the pthread_t of an exited thread valid
  // until it is joined or detached, and a clock ID obtained before the thread
  // exited is affected the same way.
  return internal::make_thread_cpu_clock(attrib->tid);
}

ErrorOr<void> Thread::kill(int sig) {
  auto state = static_cast<DetachState>(
      attrib->detach_state.load(cpp::MemoryOrder::RELAXED));
  switch (state) {
  case DetachState::EXITING:
    // The thread is exiting, or has already exited. POSIX.1-2024 requires that
    // pthread_kill does not return ESRCH because the pthread_t (unlike the OS
    // TID) is still valid. Calling tgkill would return ESRCH (or target a
    // recycled TID), so we return success directly. We only need to "request
    // that a signal be delivered", and not actually make sure it has been
    // handled. A zombie thread cannot handle signals.
    return {};
  case DetachState::JOINABLE:
  case DetachState::DETACHED:
    // A thread in these states can handle a signal. Note that a JOINABLE thread
    // can transition to the EXITING state at any moment (and a DETACHED thread
    // can disappear), but we're not allowed to take any locks to prevent that
    // from happening (this function needs to be async-signal-safe).
    break;
  }

  pid_t pid = linux_syscalls::getpid();
  auto result = linux_syscalls::tgkill(pid, attrib->tid, sig);

  if (!result.has_value()) {
    if (result.error() == ESRCH) {
      // Either the thread has exited since we've checked its state, or this
      // object is corrupted. The latter is UB, so we're going to assume the
      // former.
      return {};
    }
    return Error(result.error());
  }
  return {};
}

namespace internal {

bool cancel_pending() {
  ThreadAttributes *attrib = current_thread().attrib;
  return attrib != nullptr &&
         attrib->cancel_state.load() == uint32_t(CancelState::ENABLE) &&
         attrib->cancel_requested.load() != 0;
}

void set_in_cancellable_call(bool inside) {
  ThreadAttributes *attrib = current_thread().attrib;
  if (attrib == nullptr)
    return;
  // Once this is clear the handler starts no timer, so checking for one after
  // it cannot miss one.
  attrib->in_cancellable_call.store(inside);
  if (!inside && attrib->cancel_timer_running.load() != 0) {
    (void)linux_syscalls::timer_delete(attrib->cancel_timer);
    attrib->cancel_timer_running.store(0);
  }
}

// Ends the calling thread because it was asked to. Exiting runs the cleanup
// handlers, innermost first, which is what lets a thread holding a lock or a
// buffer give it up before it goes.
[[noreturn]] void cancel_self() {
  ThreadAttributes *attrib = current_thread().attrib;
  // Further requests are of no interest, and a handler that reaches a
  // cancellation point of its own must not start this again.
  attrib->cancel_state.store(uint32_t(CancelState::DISABLE));
  set_in_cancellable_call(false);
  // What joining gives back has to be stored where join reads it, the same
  // way an ordinary return from the thread's function is.
  attrib->retval.posix_retval = canceled();
  thread_exit(ThreadReturnValue(canceled()), ThreadStyle::POSIX);
}

// What a cancellation point calls once the thread machinery is in the link.
// Declared weak where the cancellation points are, so that this definition is
// found only by a program which has threads in it.
void reach_cancel_point() {
  if (cancel_pending())
    cancel_self();
}

} // namespace internal

void thread_exit(ThreadReturnValue retval, ThreadStyle style) {
  auto attrib = current_thread().attrib;
  attrib->retval = retval;

  // The very first thing we do is to call the thread's atexit callbacks.
  // These callbacks could be the ones registered by the language runtimes,
  // for example, the destructors of thread local objects. They can also
  // be destructors of the TSS objects set using API like pthread_setspecific.
  // NOTE: We cannot call the atexit callbacks as part of the
  // cleanup_thread_resources function as that function can be called from a
  // different thread. The destructors of thread local and TSS objects should
  // be called by the thread which owns them.
  internal::call_atexit_callbacks();

  // Anything this thread allocated for a module opened after it started is
  // its own, so it goes back now. The callbacks above may have touched such a
  // module's thread locals, so this comes after them.
  elf::release_dynamic_thread_blocks();

  // Nothing of the program's runs from here, except a signal handler, which
  // is why signals are kept out first.
  if (attrib->shadow_call_stack != nullptr) {
    signals::block_all();
    scs::release(attrib->shadow_call_stack);
    attrib->shadow_call_stack = nullptr;
  }

  uint32_t joinable_state = uint32_t(DetachState::JOINABLE);
  if (!attrib->detach_state.compare_exchange_strong(
          joinable_state, uint32_t(DetachState::EXITING))) {
    // Thread is detached. It cannot give back the stack it is running on,
    // so the next thread to be created does, once the kernel has cleared the
    // tid to say this one is gone.
    push_unreaped(attrib);
    linux_syscalls::exit(0);
  }

  if (style == ThreadStyle::POSIX)
    linux_syscalls::exit(
        static_cast<int>(reinterpret_cast<uintptr_t>(retval.posix_retval)));
  else
    linux_syscalls::exit(retval.stdc_retval);
}

} // namespace LIBC_NAMESPACE_DECL
