//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A chain of three libraries. Only the first has a run path, a DT_RPATH, which
/// has to serve for finding the last as well. The directory has a long name.
///
//===----------------------------------------------------------------------===//

extern "C" {
#if defined(LIBC_TEST_RPATH_LEAF)
int llvm_libc_rpath_leaf() { return 3; }
#elif defined(LIBC_TEST_RPATH_MIDDLE)
int llvm_libc_rpath_leaf();
int llvm_libc_rpath_middle() { return llvm_libc_rpath_leaf(); }
#else
int llvm_libc_rpath_middle();
int llvm_libc_rpath_outer() { return llvm_libc_rpath_middle(); }
#endif
}
