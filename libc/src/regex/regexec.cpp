//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of regexec.
///
//===----------------------------------------------------------------------===//

#include "src/regex/regexec.h"

#include "hdr/limits_macros.h"
#include "hdr/regex_macros.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/null_check.h"
#include "src/regex/regex_engine.h"
#include "src/regex/regex_matcher.h"
#include "src/string/string_utils.h"

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, regexec,
                   (const regex_t *__restrict preg,
                    const char *__restrict string, size_t nmatch,
                    regmatch_t *__restrict pmatch, int eflags)) {
  LIBC_CRASH_ON_NULLPTR(preg);
  LIBC_CRASH_ON_NULLPTR(string);
  // A pattern that has been freed matches nothing.
  if (preg->__internal == nullptr)
    return REG_NOMATCH;

  const auto *compiled = static_cast<const regex::Compiled *>(preg->__internal);
  // With REG_STARTEND the text is what pmatch[0] delimits, and may hold NULs.
  size_t offset = 0;
  size_t length = 0;
  if ((eflags & REG_STARTEND) != 0) {
    LIBC_CRASH_ON_NULLPTR(pmatch);
    if (pmatch[0].rm_so < 0 || pmatch[0].rm_eo < pmatch[0].rm_so)
      return REG_NOMATCH;
    offset = static_cast<size_t>(pmatch[0].rm_so);
    length = static_cast<size_t>(pmatch[0].rm_eo) - offset;
  } else {
    length = internal::string_length(string);
  }
  // An offset has to fit in a regoff_t, which is an int as in glibc.
  if (length > static_cast<size_t>(INT_MAX))
    return REG_ESPACE;

  regex::Matcher matcher(*compiled, string + offset, length, eflags);
  regex::Matcher::Span groups[regex::MAX_GROUPS];
  if (!matcher.search(0, groups))
    return REG_NOMATCH;

  // REG_NOSUB says the caller does not want offsets, so nothing is written
  // even if it passed a buffer.
  if (pmatch == nullptr || (compiled->cflags & REG_NOSUB) != 0)
    return 0;

  for (size_t i = 0; i < nmatch; ++i) {
    if (i < regex::MAX_GROUPS) {
      // Offsets are from the start of the string, not of the delimited part.
      const int32_t shift =
          groups[i].start < 0 ? 0 : static_cast<int32_t>(offset);
      pmatch[i].rm_so = static_cast<regoff_t>(groups[i].start + shift);
      pmatch[i].rm_eo = static_cast<regoff_t>(groups[i].end + shift);
    } else {
      pmatch[i].rm_so = -1;
      pmatch[i].rm_eo = -1;
    }
  }
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
