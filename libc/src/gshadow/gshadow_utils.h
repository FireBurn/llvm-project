//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Declarations of helper functions and parser for gshadow.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_GSHADOW_GSHADOW_UTILS_H
#define LLVM_LIBC_SRC_GSHADOW_GSHADOW_UTILS_H

#include "hdr/types/size_t.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/CPP/span.h"
#include "src/__support/error_or.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/__support/pwd/field_tokenizer.h"
#include "src/__support/pwd/flat_file_db.h"

namespace LIBC_NAMESPACE_DECL {
namespace gshadow {

// Splits a comma separated field in place into |out|, which has room for
// |max| pointers counting the null which ends the list.
bool split_names(cpp::span<char> field, char **out, size_t max);

// Parses a colon separated line in place into |entry|, putting the two name
// lists in the arrays given. The error is EINVAL for a line that is not an
// entry, and ERANGE for one with more names than the arrays hold.
ErrorOr<void> parse_line_into(cpp::span<char> line, struct sgrp *entry,
                              char **admins, size_t max_admins, char **members,
                              size_t max_members);

// The same, with the arrays in `scratch`. The error is ERANGE if they do not
// fit, and the line is then unchanged.
ErrorOr<void> parse_line_with(cpp::span<char> line, cpp::span<char> scratch,
                              struct sgrp *entry);

} // namespace gshadow

namespace pwd {

template <>
LIBC_INLINE ErrorOr<void> parse_line<struct sgrp>(cpp::span<char> line,
                                                  cpp::span<char> scratch,
                                                  struct sgrp *entry) {
  return gshadow::parse_line_with(line, scratch, entry);
}

} // namespace pwd

namespace gshadow_db {

// Overrides the shadow group file path, for testing.
void TESTONLY_set_gshadow_path(const char *path);

// Which file the lookups read.
const char *path();

ErrorOr<void> open();
ErrorOr<void> close();
ErrorOr<struct sgrp *> read_next();

// Reads the next record into `buffer`, which everything in the entry then
// points into. Returns false at the end of the file. The error is ERANGE for a
// record that does not fit, which the next call then reads again.
ErrorOr<bool> read_next_into(cpp::span<char> buffer, struct sgrp *entry);

} // namespace gshadow_db
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_GSHADOW_GSHADOW_UTILS_H
