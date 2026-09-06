//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Implementation of getsgent_r
///
//===----------------------------------------------------------------------===//

#include "src/gshadow/getsgent_r.h"

#include "hdr/errno_macros.h"
#include "hdr/types/struct_sgrp.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"
#include "src/gshadow/gshadow_r_utils.h"
#include "src/gshadow/gshadow_utils.h"

namespace LIBC_NAMESPACE_DECL {

// The iteration this walks is the one every caller shares, so this is reentrant
// only in that the record is read into the caller's buffer.
LLVM_LIBC_FUNCTION(int, getsgent_r,
                   (struct sgrp * sgbuf, char *buf, size_t buflen,
                    struct sgrp **sgbufp)) {
  if (sgbufp != nullptr)
    *sgbufp = nullptr;
  if (sgbuf == nullptr || buf == nullptr || sgbufp == nullptr)
    return EINVAL;

  gshadow_r::Split split;
  if (!gshadow_r::split_buffer(buf, buflen, &split))
    return ERANGE;

  auto found = gshadow_db::read_next_into(split.line, sgbuf);
  if (!found.has_value())
    return found.error();
  if (!found.value())
    return ENOENT; // The end of the file.

  // The names are in the caller's buffer, but the lists of them are not yet.
  if (!gshadow_r::copy_list(sgbuf->sg_adm, split.admins, split.max_admins) ||
      !gshadow_r::copy_list(sgbuf->sg_mem, split.members, split.max_members))
    return ERANGE;
  *sgbufp = sgbuf;
  return 0;
}

} // namespace LIBC_NAMESPACE_DECL
