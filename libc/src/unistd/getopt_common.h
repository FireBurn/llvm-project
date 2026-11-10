//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Shared internals of the getopt family
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_UNISTD_GETOPT_COMMON_H
#define LLVM_LIBC_SRC_UNISTD_GETOPT_COMMON_H

#include "hdr/types/FILE.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/optional.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/stdio/generic/stream_printf.h"
#include "src/stdio/stderr.h"
#include "src/stdlib/environ_internal.h"

namespace LIBC_NAMESPACE_DECL {

template <typename T> struct RefWrapper {
  RefWrapper() = delete;
  constexpr RefWrapper(T *p) : ptr{p} {}
  constexpr RefWrapper(const RefWrapper &) = default;
  RefWrapper &operator=(const RefWrapper &) = default;
  operator T &() { return *ptr; }
  T &get() { return *ptr; }
  T *ptr;
};

struct GetoptContext {
  RefWrapper<char *> optarg;
  RefWrapper<int> optind;
  RefWrapper<int> optopt;
  RefWrapper<unsigned> optpos;

  RefWrapper<int> opterr;

  FILE *errstream;

  // The first operand stepped over to reach the cluster of options being read,
  // or zero. The operands move behind the cluster once it has been read.
  int first_operand = 0;

  GetoptContext &operator=(const GetoptContext &) = default;

  template <typename... Ts> void report_error(const char *fmt, Ts... ts) {
    if (opterr)
      (void)internal::stream_printf(
          errstream ? errstream
                    : reinterpret_cast<FILE *>(LIBC_NAMESPACE::stderr),
          fmt, ts...);
  }
};

struct OptstringParser {
  using value_type = struct {
    char c;
    bool arg;
    bool optional; ///< "c::", the GNU form, whose argument has to be attached.
  };

  cpp::string_view optstring;

  struct iterator {
    cpp::string_view curr;

    iterator operator++() {
      curr = curr.substr(1);
      return *this;
    }

    bool operator!=(iterator other) { return curr.data() != other.curr.data(); }

    value_type operator*() {
      value_type r{curr.front(), false, false};
      if (!curr.substr(1).empty() && curr.substr(1).front() == ':') {
        this->operator++();
        r.arg = true;
        if (!curr.substr(1).empty() && curr.substr(1).front() == ':') {
          this->operator++();
          r.optional = true;
        }
      }
      return r;
    }
  };

  iterator begin() {
    // The mode a leading '+' or '-' picks and the ':' after it are not options.
    size_t skip = 0;
    if (optstring.front() == '-' || optstring.front() == '+')
      ++skip;
    if (skip < optstring.size() && optstring[skip] == ':')
      ++skip;
    return {optstring.substr(skip)};
  }

  iterator end() { return {optstring.substr(optstring.size())}; }
};

// A leading '-' in the option string makes every operand come back as an
// option with the value 1, its text in optarg, in the order they were given.
LIBC_INLINE bool returns_operands_in_order(const char *optstring) {
  return optstring[0] == '-';
}

// Whether errors in the option string's arguments are reported by returning
// ':' rather than '?': a ':' first, or after the leading '+' or '-'.
LIBC_INLINE bool starts_with_colon(const char *optstring) {
  if (optstring[0] == '+' || optstring[0] == '-')
    ++optstring;
  return optstring[0] == ':';
}

LIBC_INLINE int getopt_scan(int argc, char *const argv[], const char *optstring,
                            GetoptContext &ctx) {
  auto failure = [&ctx](int ret = -1) {
    ctx.optpos.get() = 0;
    return ret;
  };

  // A caller which means to scan the arguments again says so by putting
  // optind back to zero, which is not an index into anything: the first
  // argument is the program's own name and was never an option. The scan
  // starts again at the one after it, and whatever was half read is
  // forgotten. Programs which parse their arguments twice rely on this.
  if (ctx.optind == 0) {
    ctx.optind.get() = 1;
    ctx.optpos.get() = 0;
  }

  if (ctx.optind >= argc || !argv[ctx.optind])
    return failure();

  cpp::string_view current =
      cpp::string_view{argv[ctx.optind]}.substr(ctx.optpos);

  auto move_forward = [&current, &ctx] {
    current = current.substr(1);
    ctx.optpos.get()++;
  };

  // If optpos is nonzero, then we are already parsing a valid flag and these
  // need not be checked.
  if (ctx.optpos == 0) {
    if (current.empty() || current[0] != '-' || current == "-") {
      if (!returns_operands_in_order(optstring))
        return failure();
      ctx.optarg.get() = const_cast<char *>(current.data());
      ctx.optind.get()++;
      return 1;
    }

    if (current == "--") {
      ctx.optind.get()++;
      return failure();
    }

    // Eat the '-' char.
    move_forward();
    if (current.empty())
      return failure();
  }

  auto find_match =
      [current, optstring]() -> cpp::optional<OptstringParser::value_type> {
    for (auto i : OptstringParser{optstring})
      if (i.c == current[0])
        return i;
    return {};
  };

  auto match = find_match();
  if (!match) {
    ctx.report_error("%s: illegal option -- %c\n", argv[0], current[0]);
    ctx.optopt.get() = current[0];
    // The character is eaten even though it named nothing. A caller that
    // carries on after an option it does not know, which is what a program
    // passing the rest of its arguments to another one does, would
    // otherwise be handed the same character for ever.
    move_forward();
    if (current.empty()) {
      ctx.optind++;
      ctx.optpos.get() = 0;
    }
    return '?';
  }

  // We've matched so eat that character.
  move_forward();
  if (match->arg && match->optional) {
    // An optional argument is the rest of this one or there is none: the next
    // argument is never taken for it.
    ctx.optarg.get() =
        current.empty() ? nullptr : const_cast<char *>(current.data());
    ctx.optind++;
    ctx.optpos.get() = 0;
  } else if (match->arg) {
    // If we found an option that takes an argument and our current is not over,
    // the rest of current is that argument. Ie, "-cabc" with opstring "c:",
    // then optarg should point to "abc". Otherwise the argument to c will be in
    // the next arg like "-c abc".
    if (!current.empty()) {
      // This const cast is fine because current was already holding a mutable
      // string, it just doesn't have the semantics to note that, we could use
      // span but it doesn't have string_view string niceties.
      ctx.optarg.get() = const_cast<char *>(current.data());
    } else {
      // One char lookahead to see if we ran out of arguments. If so, return ':'
      // if the first character of optstring is ':'. optind moves past the
      // option all the same, or the next call would be given it again.
      if (ctx.optind + 1 >= argc || !argv[ctx.optind + 1]) {
        ctx.report_error("%s: option requires an argument -- %c\n", argv[0],
                         match->c);
        ctx.optind++;
        return failure(starts_with_colon(optstring) ? ':' : '?');
      }
      ctx.optarg.get() = argv[++ctx.optind];
    }
    ctx.optind++;
    ctx.optpos.get() = 0;
  } else if (current.empty()) {
    // If this argument is now empty we are safe to move onto the next one.
    ctx.optind++;
    ctx.optpos.get() = 0;
  }

  return match->c;
}

// Whether an option is still an option when it comes after an operand. This
// is what lets "mount tmpfs /tmp -t tmpfs" be read the way it is written,
// which a great deal of software relies on. A leading '+' or '-' in the
// option string asks for the plain POSIX order instead, as does
// POSIXLY_CORRECT in the environment.
LIBC_INLINE bool options_may_follow_operands(const char *optstring) {
  if (optstring[0] == '+' || optstring[0] == '-')
    return false;
  return internal::EnvironmentManager::get_instance().get("POSIXLY_CORRECT") ==
         nullptr;
}

// Moves argv[src] down to argv[dest], pushing what was there along by one.
LIBC_INLINE void move_into_place(char *const argv[], int dest, int src) {
  char **args = const_cast<char **>(argv);
  char *moved = args[src];
  for (int i = src; i > dest; --i)
    args[i] = args[i - 1];
  args[dest] = moved;
}

// Runs one scan with the operands stepped over, then puts them back in front
// of whatever is left. The operands keep their order among themselves and
// end up after the options, which is where a caller reading argv from optind
// expects to find them.
template <typename Scan>
LIBC_INLINE int getopt_permuting(int argc, char *const argv[],
                                 const char *optstring, GetoptContext &ctx,
                                 Scan scan) {
  if (ctx.optind == 0) {
    ctx.optind.get() = 1;
    ctx.optpos.get() = 0;
  }

  if (ctx.optpos == 0)
    ctx.first_operand = 0;
  const int skipped = ctx.first_operand != 0 ? ctx.first_operand : ctx.optind;
  if (options_may_follow_operands(optstring) && ctx.optpos == 0) {
    int i = ctx.optind;
    for (;; ++i) {
      if (i >= argc || argv[i] == nullptr) {
        // Nothing but operands is left, so the scan is over and argv is
        // already in the order the caller wants.
        ctx.optpos.get() = 0;
        return -1;
      }
      if (argv[i][0] == '-' && argv[i][1] != '\0')
        break;
    }
    ctx.optind.get() = i;
  }

  const int resumed = ctx.optind;
  int result = scan(argc, argv, optstring, ctx);

  // The words this scan consumed are carried back over the operands it
  // stepped over, so that optind keeps naming the first thing not yet read.
  if (resumed > skipped && ctx.optpos != 0)
    ctx.first_operand = skipped;
  if (resumed > skipped && ctx.optpos == 0) {
    const int taken = ctx.optind - resumed;
    for (int i = 0; i < taken; ++i)
      move_into_place(argv, skipped + i, ctx.optind - taken + i);
    ctx.optind.get() = skipped + taken;
  }
  return result;
}

LIBC_INLINE int getopt_r(int argc, char *const argv[], const char *optstring,
                         GetoptContext &ctx) {
  return getopt_permuting(argc, argv, optstring, ctx, getopt_scan);
}

namespace impl {

// The state the public entry points share. getopt and getopt_long parse the
// same argv and must agree on how far through it they are.
extern GetoptContext ctx;

} // namespace impl

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_UNISTD_GETOPT_COMMON_H
