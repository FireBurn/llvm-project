//===-- Definition of macros from sched.h ---------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_LINUX_SCHED_MACROS_H
#define LLVM_LIBC_MACROS_LINUX_SCHED_MACROS_H

// Definitions of SCHED_* macros must match was linux as at:
// https://elixir.bootlin.com/linux/latest/source/include/uapi/linux/sched.h

// Posix required
#define SCHED_OTHER 0
#ifdef __ANDROID__
// bionic's name for it, spelled as <linux/sched.h> does so that a program
// which includes both has no redefinition.
#define SCHED_NORMAL 0
#endif
#define SCHED_FIFO 1
#define SCHED_RR 2

// Linux extensions
#define SCHED_BATCH 3
#define SCHED_ISO 4 // Not yet implemented, reserved.
#define SCHED_IDLE 5
#define SCHED_DEADLINE 6
#define SCHED_EXT 7

// Asked for alongside a policy, to say that a child should not inherit
// the elevated one. The kernel reads it from the same word.
#define SCHED_RESET_ON_FORK 0x40000000

// Linux-specific flags for clone.
#define CLONE_CHILD_CLEARTID 0x00200000
#define CLONE_CHILD_SETTID 0x01000000
#define CLONE_CLEAR_SIGHAND 0x100000000ULL
#define CLONE_DETACHED 0x00400000
#define CLONE_FILES 0x00000400
#define CLONE_FS 0x00000200
#define CLONE_INTO_CGROUP 0x200000000ULL
#define CLONE_IO 0x80000000
#define CLONE_NEWCGROUP 0x02000000
#define CLONE_NEWTIME 0x00000080
#define CLONE_NEWIPC 0x08000000
#define CLONE_NEWNET 0x40000000
#define CLONE_NEWNS 0x00020000
#define CLONE_NEWPID 0x20000000
#define CLONE_NEWUSER 0x10000000
#define CLONE_NEWUTS 0x04000000
#define CLONE_PARENT 0x00008000
#define CLONE_PARENT_SETTID 0x00100000
#define CLONE_PIDFD 0x00001000
#define CLONE_PTRACE 0x00002000
#define CLONE_SETTLS 0x00080000
#define CLONE_SIGHAND 0x00000800
#define CLONE_SYSVSEM 0x00040000
#define CLONE_THREAD 0x00010000
#define CLONE_UNTRACED 0x00800000
#define CLONE_VFORK 0x00004000
#define CLONE_VM 0x00000100

// The low byte of the flags given to clone is the signal sent to the parent
// when the child exits.
#define CSIGNAL 0x000000ff

#define CPU_SETSIZE __CPU_SETSIZE
#define NCPUBITS __NCPUBITS
#if defined(__ANDROID__) && !defined(LIBC_FULL_BUILD)
// As in bionic, only counting is a function in the library.
#define __CPU_OP_S(setsize, destset, srcset1, srcset2, op)                     \
  (__extension__({                                                             \
    cpu_set_t *__dst = (destset);                                              \
    const __cpu_set_mask_t *__a = (srcset1)->__bits;                           \
    const __cpu_set_mask_t *__b = (srcset2)->__bits;                           \
    __SIZE_TYPE__ __n = (setsize) / sizeof(__cpu_set_mask_t);                  \
    for (__SIZE_TYPE__ __i = 0; __i < __n; ++__i)                              \
      __dst->__bits[__i] = __a[__i] op __b[__i];                               \
  }))
#define CPU_AND_S(setsize, destset, srcset1, srcset2)                          \
  __CPU_OP_S(setsize, destset, srcset1, srcset2, &)
#define CPU_OR_S(setsize, destset, srcset1, srcset2)                           \
  __CPU_OP_S(setsize, destset, srcset1, srcset2, |)
#define CPU_XOR_S(setsize, destset, srcset1, srcset2)                          \
  __CPU_OP_S(setsize, destset, srcset1, srcset2, ^)
#define CPU_ZERO_S(setsize, set) __builtin_memset((set), 0, (setsize))
#define CPU_EQUAL_S(setsize, set1, set2)                                       \
  (__builtin_memcmp((set1), (set2), (setsize)) == 0)
#define CPU_COUNT_S(setsize, set) __sched_cpucount((setsize), (set))
#define CPU_SET_S(cpu, setsize, set)                                           \
  (__extension__({                                                             \
    __SIZE_TYPE__ __cpu = (cpu);                                               \
    if (__cpu < 8 * (setsize))                                                 \
      (set)->__bits[__cpu / (8 * sizeof(__cpu_set_mask_t))] |=                 \
          1UL << (__cpu % (8 * sizeof(__cpu_set_mask_t)));                     \
  }))
#define CPU_CLR_S(cpu, setsize, set)                                           \
  (__extension__({                                                             \
    __SIZE_TYPE__ __cpu = (cpu);                                               \
    if (__cpu < 8 * (setsize))                                                 \
      (set)->__bits[__cpu / (8 * sizeof(__cpu_set_mask_t))] &=                 \
          ~(1UL << (__cpu % (8 * sizeof(__cpu_set_mask_t))));                  \
  }))
#define CPU_ISSET_S(cpu, setsize, set)                                         \
  (__extension__({                                                             \
    __SIZE_TYPE__ __cpu = (cpu);                                               \
    __cpu < 8 * (setsize) &&                                                   \
        ((set)->__bits[__cpu / (8 * sizeof(__cpu_set_mask_t))] &               \
         (1UL << (__cpu % (8 * sizeof(__cpu_set_mask_t))))) != 0;              \
  }))
#define CPU_AND(destset, srcset1, srcset2)                                     \
  CPU_AND_S(sizeof(cpu_set_t), destset, srcset1, srcset2)
#define CPU_OR(destset, srcset1, srcset2)                                      \
  CPU_OR_S(sizeof(cpu_set_t), destset, srcset1, srcset2)
#define CPU_XOR(destset, srcset1, srcset2)                                     \
  CPU_XOR_S(sizeof(cpu_set_t), destset, srcset1, srcset2)
#define CPU_ZERO(set) CPU_ZERO_S(sizeof(cpu_set_t), set)
#define CPU_EQUAL(set1, set2) CPU_EQUAL_S(sizeof(cpu_set_t), set1, set2)
#define CPU_COUNT(set) CPU_COUNT_S(sizeof(cpu_set_t), set)
#define CPU_SET(cpu, set) CPU_SET_S(cpu, sizeof(cpu_set_t), set)
#define CPU_CLR(cpu, set) CPU_CLR_S(cpu, sizeof(cpu_set_t), set)
#define CPU_ISSET(cpu, set) CPU_ISSET_S(cpu, sizeof(cpu_set_t), set)
#else
#define CPU_AND_S(setsize, destset, srcset1, srcset2)                          \
  __sched_andcpuset(setsize, destset, srcset1, srcset2)
#define CPU_AND(destset, srcset1, srcset2)                                     \
  CPU_AND_S(sizeof(cpu_set_t), destset, srcset1, srcset2)
#define CPU_CLR_S(cpu, setsize, set) __sched_clrcpuset(cpu, setsize, set)
#define CPU_CLR(cpu, set) CPU_CLR_S(cpu, sizeof(cpu_set_t), set)
#define CPU_COUNT_S(setsize, set) __sched_getcpucount(setsize, set)
#define CPU_COUNT(set) CPU_COUNT_S(sizeof(cpu_set_t), set)
#define CPU_EQUAL_S(setsize, set1, set2) __sched_cpuequal(setsize, set1, set2)
#define CPU_EQUAL(set1, set2) CPU_EQUAL_S(sizeof(cpu_set_t), set1, set2)
#define CPU_ZERO_S(setsize, set) __sched_setcpuzero(setsize, set)
#define CPU_ZERO(set) CPU_ZERO_S(sizeof(cpu_set_t), set)
#define CPU_SET_S(cpu, setsize, set) __sched_setcpuset(cpu, setsize, set)
#define CPU_SET(cpu, set) CPU_SET_S(cpu, sizeof(cpu_set_t), set)
#define CPU_ISSET_S(cpu, setsize, set) __sched_getcpuisset(cpu, setsize, set)
#define CPU_ISSET(cpu, set) CPU_ISSET_S(cpu, sizeof(cpu_set_t), set)
#define CPU_OR_S(setsize, destset, srcset1, srcset2)                           \
  __sched_orcpuset(setsize, destset, srcset1, srcset2)
#define CPU_OR(destset, srcset1, srcset2)                                      \
  CPU_OR_S(sizeof(cpu_set_t), destset, srcset1, srcset2)
#define CPU_XOR_S(setsize, destset, srcset1, srcset2)                          \
  __sched_xorcpuset(setsize, destset, srcset1, srcset2)
#define CPU_XOR(destset, srcset1, srcset2)                                     \
  CPU_XOR_S(sizeof(cpu_set_t), destset, srcset1, srcset2)
#endif

#define CPU_ALLOC_SIZE(count)                                                  \
  ((((count) + NCPUBITS - 1) / NCPUBITS) * sizeof(__cpu_set_mask_t))
#define CPU_ALLOC(count) __sched_cpualloc(count)
#define CPU_FREE(set) __sched_cpufree(set)

#endif // LLVM_LIBC_MACROS_LINUX_SCHED_MACROS_H
