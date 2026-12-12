//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of struct mallinfo and struct mallinfo2.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_TYPES_STRUCT_MALLINFO_H
#define LLVM_LIBC_TYPES_STRUCT_MALLINFO_H

#include "size_t.h"

// What the allocator has taken from the system and what it is doing with
// it. The older form counts in ints, which overflow on a large heap, which
// is why the second one exists.
#ifdef __ANDROID__
#include "size_t.h"
#define __MALLINFO_COUNT size_t // bionic's counts are not ints
#else
#define __MALLINFO_COUNT int
#endif

struct mallinfo {
  __MALLINFO_COUNT arena;   // Space taken from the system, mappings aside.
  __MALLINFO_COUNT ordblks; // Free chunks.
  __MALLINFO_COUNT smblks;  // Free chunks on the fast lists.
  __MALLINFO_COUNT hblks;   // Mappings made for large allocations.
  __MALLINFO_COUNT hblkhd;  // Space in those mappings.
  __MALLINFO_COUNT
  usmblks; // Always zero; it is kept for the older shape of this.
  __MALLINFO_COUNT fsmblks;  // Space on the fast lists.
  __MALLINFO_COUNT uordblks; // Space handed out.
  __MALLINFO_COUNT fordblks; // Space free.
  __MALLINFO_COUNT keepcost; // The part at the top which could be given back.
};

#endif // LLVM_LIBC_TYPES_STRUCT_MALLINFO_H
