//===-- Definition of Linux signal number macros --------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_LINUX_SIGNAL_MACROS_H
#define LLVM_LIBC_MACROS_LINUX_SIGNAL_MACROS_H

#include "../../__llvm-libc-common.h"

#define SIGHUP 1
#define SIGINT 2
#define SIGQUIT 3
#define SIGILL 4
#define SIGTRAP 5
#define SIGABRT 6
#define SIGIOT 6
#define SIGBUS 7
#define SIGFPE 8
#define SIGKILL 9
#define SIGUSR1 10
#define SIGSEGV 11
#define SIGUSR2 12
#define SIGPIPE 13
#define SIGALRM 14
#define SIGTERM 15
#define SIGSTKFLT 16
#define SIGCHLD 17
#define SIGCLD SIGCHLD
#define SIGCONT 18
#define SIGSTOP 19
#define SIGTSTP 20
#define SIGTTIN 21
#define SIGTTOU 22
#define SIGURG 23
#define SIGXCPU 24
#define SIGXFSZ 25
#define SIGVTALRM 26
#define SIGPROF 27
#define SIGWINCH 28
#define SIGIO 29
#define SIGPOLL SIGIO
#define SIGPWR 30
#define SIGSYS 31

// All signal numbers need to be less than this constant.
#define NSIG 65
#define _NSIG NSIG

// The first two real time signals are kept for the library: the thread
// cancellation request, and the request each thread is sent to change its
// credentials along with the rest of the process. glibc keeps the same two.
#define SIGRTMIN 34
// SIGRTMAX is the largest allowed value for the runtime signal.
#define SIGRTMAX (NSIG - 1)

#ifdef __ANDROID__
// The kernel's range of real time signals, which the platform's own code
// counts from rather than from SIGRTMIN. The uapi headers define the same.
#define __SIGRTMIN 32
#define __SIGRTMAX 64

// The sigaction flag that leaves the tag bits of a fault address in si_addr,
// which the crash handler sets. The uapi headers define it.
#define SA_EXPOSE_TAGBITS 0x00000800

// The names the uapi headers give the si_code values: the tests for a code
// from the kernel or from a process, the highest value for each signal, and
// the codes particular to one architecture.
#define SI_FROMUSER(siptr) ((siptr)->si_code <= 0)
#define SI_FROMKERNEL(siptr) ((siptr)->si_code > 0)
#define __ILL_BREAK 10
#define __ILL_BNDMOD 11
#define NSIGILL 11
#define __FPE_DECOVF 9
#define __FPE_DECDIV 10
#define __FPE_DECERR 11
#define __FPE_INVASC 12
#define __FPE_INVDEC 13
#define NSIGFPE 15
#define NSIGSEGV 10
#define NSIGBUS 5
#define NSIGTRAP 6
#define NSIGCHLD 6
#define NSIGPOLL 6
#define NSIGSYS 2
#endif // __ANDROID__

// The size of a buffer which holds any name sig2str gives, with its null.
#define SIG2STR_MAX 32

// A sigset_t is an array of long values. Each bit of it corresponds to a
// signal, adjusted by 1. That is, bit 0 corresponds to signal number 1, bit 1
// to signal number 2 and so on. It holds 1024 bits, as glibc's and musl's do,
// of which the kernel reads the first NSIG - 1. The first macro is the size
// of the array in long words, the second what the kernel is told the size of
// a signal set is, in bytes.
#ifdef __ANDROID__
// bionic's LP64 sigset_t is the kernel's: one word of 64 signals.
#define __NSIGSET_WORDS 1
#else
#define __NSIGSET_WORDS (1024 / (sizeof(unsigned long) * 8))
#endif
#define __KERNEL_SIGSET_BYTES ((NSIG - 1) / 8)

#define SIG_BLOCK 0   // For blocking signals
#define SIG_UNBLOCK 1 // For unblocking signals
#define SIG_SETMASK 2 // For setting signal mask

// Flag values to be used for setting sigaction.sa_flags.
#define SA_NOCLDSTOP 0x00000001
#define SA_NOCLDWAIT 0x00000002
#define SA_SIGINFO 0x00000004
#define SA_RESTART 0x10000000
#define SA_ONSTACK 0x08000000
#define SA_NODEFER 0x40000000
#define SA_RESETHAND 0x80000000
// Like the kernel, do not define SA_RESTORER on RISC-V, whose struct sigaction
// has no sa_restorer field.
#if !defined(__riscv)
#define SA_RESTORER 0x04000000
#endif

// Signal stack flags
#define SS_ONSTACK 0x1
#define SS_DISABLE 0x2

#if defined(__x86_64__) || defined(__i386__) || defined(__riscv)
#define MINSIGSTKSZ 2048
#define SIGSTKSZ 8192
#elif defined(__aarch64__)
#define MINSIGSTKSZ 5120
#define SIGSTKSZ 16384
#else
#error "Signal stack sizes not defined for your platform."
#endif

// Plain casts, as glibc spells these, rather than reinterpret_cast in C++:
// the compiler folds a plain cast of zero into a constant, so SIG_DFL can
// appear in a static_assert, which programs that check it against the
// kernel's value rely on.
#define SIG_ERR ((void (*)(int)) - 1)
#define SIG_DFL ((void (*)(int))0)
#define SIG_IGN ((void (*)(int))1)
#define SIG_HOLD ((void (*)(int))2)

// SIGILL si_codes
#define ILL_ILLOPC 1 // Illegal opcode
#define ILL_ILLOPN 2 // Illegal operand
#define ILL_ILLADR 3 // Illegal addressing mode
#define ILL_ILLTRP 4 // Illegal trap
#define ILL_PRVOPC 5 // Privileged opcode
#define ILL_PRVREG 6 // Privileged register
#define ILL_COPROC 7 // Coprocessor error
#define ILL_BADSTK 8 // Internal stack error
#define ILL_BADIADDR 9 // Unimplemented instruction address

// SIGFPE si_codes
#define FPE_INTDIV 1 // Integer divide by zero
#define FPE_INTOVF 2 // Integer overflow
#define FPE_FLTDIV 3 // Floating-point divide by zero
#define FPE_FLTOVF 4 // Floating-point overflow
#define FPE_FLTUND 5 // Floating-point underflow
#define FPE_FLTRES 6 // Floating-point inexact result
#define FPE_FLTINV 7 // Invalid floating-point operation
#define FPE_FLTSUB 8 // Subscript out of range
#define FPE_FLTUNK 14   // Undiagnosed floating-point exception
#define FPE_CONDTRAP 15 // Trap on condition

// SIGSEGV si_codes
#define SEGV_MAPERR 1 // Address not mapped to object
#define SEGV_ACCERR 2 // Invalid permissions for mapped object
#define SEGV_BNDERR 3 // Failed address bound check
#define SEGV_PKUERR 4 // Failed protection key check
#define SEGV_ACCADI 5 // Memory disambiguation not on for the mapping
#define SEGV_ADIDERR 6 // Disrupting memory corruption error
#define SEGV_ADIPERR 7 // Precise memory corruption error
#define SEGV_MTEAERR 8 // Memory tagging fault reported later
#define SEGV_MTESERR 9 // Memory tagging fault reported at once
#define SEGV_CPERR 10  // Control flow protection fault

// SIGBUS si_codes
#define BUS_ADRALN 1 // Invalid address alignment
#define BUS_ADRERR 2 // Non-existent physical address
#define BUS_OBJERR 3 // Object-specific hardware error
#define BUS_MCEERR_AR 4 // Hardware memory error, action required
#define BUS_MCEERR_AO 5 // Hardware memory error, action optional

// SIGTRAP si_codes
#define TRAP_BRKPT 1 // Process breakpoint
#define TRAP_TRACE 2 // Process trace trap
#define TRAP_BRANCH 3 // Process taken a branch trap
#define TRAP_HWBKPT 4 // Hardware breakpoint or watchpoint
#define TRAP_UNK 5    // Undiagnosed trap
#define TRAP_PERF 6   // Performance monitoring counter overflow

// SIGCHLD si_codes
#define CLD_EXITED 1    // child has exited
#define CLD_KILLED 2    // child was killed
#define CLD_DUMPED 3    // child terminated abnormally
#define CLD_TRAPPED 4   // traced child has trapped
#define CLD_STOPPED 5   // child has stopped
#define CLD_CONTINUED 6 // stopped child has continued

// SIGPOLL si_codes
#define POLL_IN 1  // Data input available
#define POLL_OUT 2 // Output buffers available
#define POLL_MSG 3 // Input message available
#define POLL_ERR 4 // I/O error
#define POLL_PRI 5 // High priority input available
#define POLL_HUP 6 // Device disconnected

// `si_code` values for SIGSYS.
#define SYS_SECCOMP 1       // Seccomp triggered
#define SYS_USER_DISPATCH 2 // Syscall user dispatch triggered

// Other si_codes.
#define SI_USER 0       // Sent by kill()
#define SI_QUEUE (-1)   // Sent by sigqueue()
#define SI_TIMER (-2)   // Expiration of a timer set by timer_settime()
#define SI_ASYNCIO (-4) // Completion of an synchronous I/O request
#define SI_MESGQ (-3)   // Arrival of a message on an empty message queue
#define SI_SIGIO (-5)   // Queued SIGIO, on older versions of Linux
#define SI_TKILL (-6)   // Sent by tkill or tgkill
#define SI_DETHREAD (-7) // Sent by execve killing the other threads
#define SI_ASYNCNL (-60) // Async name lookup completion
#define SI_KERNEL 128    // Sent by the kernel

// `sigev_notify` values for `struct sigevent`.
#define SIGEV_SIGNAL 0
#define SIGEV_NONE 1
#define SIGEV_THREAD 2
#define SIGEV_THREAD_ID 4

// The name SA_NODEFER had before POSIX, still used by a good deal of code.
#define SA_NOMASK SA_NODEFER

#endif // LLVM_LIBC_MACROS_LINUX_SIGNAL_MACROS_H
