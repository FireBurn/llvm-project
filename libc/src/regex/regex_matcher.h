//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Backtracking matcher for POSIX regular expressions
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_REGEX_REGEX_MATCHER_H
#define LLVM_LIBC_SRC_REGEX_REGEX_MATCHER_H

#include "hdr/func/free.h"
#include "hdr/func/malloc.h"
#include "hdr/func/realloc.h"
#include "hdr/regex_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/size_t.h"
#include "src/__support/CPP/algorithm.h"
#include "src/__support/ctype_utils.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include "src/regex/regex_engine.h"

namespace LIBC_NAMESPACE_DECL {
namespace regex {

// A growing array of a trivially copyable type.
template <typename T> class Stack {
  T *items = nullptr;
  size_t count = 0;
  size_t capacity = 0;

public:
  LIBC_INLINE Stack() = default;
  Stack(const Stack &) = delete;
  Stack &operator=(const Stack &) = delete;
  LIBC_INLINE ~Stack() { ::free(items); }

  LIBC_INLINE size_t size() const { return count; }
  LIBC_INLINE T &operator[](size_t i) { return items[i]; }
  LIBC_INLINE T &back() { return items[count - 1]; }
  LIBC_INLINE void pop() { --count; }
  LIBC_INLINE void clear() { count = 0; }

  [[nodiscard]] LIBC_INLINE bool push(const T &item) {
    if (count == capacity) {
      const size_t wanted = capacity == 0 ? 32 : capacity * 2;
      T *grown = static_cast<T *>(::realloc(items, wanted * sizeof(T)));
      if (grown == nullptr)
        return false;
      items = grown;
      capacity = wanted;
    }
    items[count++] = item;
    return true;
  }
};

// Matches a parsed pattern against a string by backtracking.
//
// What is left to match is a node and a list of frames to go on with after it.
// Equal frames are stored once, so equal states have equal indices, and a
// state that was explored before is not explored again. That keeps patterns
// such as "(a*)*b" from taking exponential time. A back-reference makes the
// outcome depend on the captures too, so patterns with one do without this and
// are limited in steps instead.
//
// All state is on the heap: the depth depends on the text, and the caller's
// stack may be small.
class Matcher {
public:
  struct Span {
    int32_t start = -1;
    int32_t end = -1;
  };

  LIBC_INLINE Matcher(const Compiled &compiled, const char *text, size_t length,
                      int eflags)
      : re(compiled), text(text), length(static_cast<int32_t>(length)),
        notbol(eflags & REG_NOTBOL), noteol(eflags & REG_NOTEOL),
        icase(compiled.cflags & REG_ICASE),
        newline(compiled.cflags & REG_NEWLINE),
        any_length(compiled.cflags & REG_NOSUB) {
    for (uint32_t i = 0; i < re.node_count; ++i)
      if (re.nodes[i].op == Op::Backref)
        has_backref = true;
  }
  Matcher(const Matcher &) = delete;
  Matcher &operator=(const Matcher &) = delete;
  LIBC_INLINE ~Matcher() {
    ::free(groups);
    ::free(slots);
  }

  // Finds the leftmost match, and the longest of those that start there.
  // Returns 0, REG_NOMATCH or REG_ESPACE.
  LIBC_INLINE int search() {
    const size_t spans = group_count();
    groups = static_cast<Span *>(::malloc(2 * spans * sizeof(Span)));
    if (groups == nullptr)
      return REG_ESPACE;
    best = groups + spans;

    // What every match has to begin with, where that is plain.
    int32_t first = re.root;
    while (first != NONE && re.nodes[first].op == Op::Concat)
      first = re.nodes[first].left;

    for (int32_t start = 0; start <= length; ++start) {
      if (is_single(first) && !single_matches(first, start))
        continue;
      if (first != NONE && re.nodes[first].op == Op::Bol &&
          !at_line_start(start))
        continue;
      const int result = match_at(start);
      if (result != REG_NOMATCH)
        return result;
      // A leading "a*" took every 'a' from here on and gave them back one at a
      // time, so starting at a later one of them cannot do better.
      if (first != NONE && re.nodes[first].op == Op::Repeat &&
          re.nodes[first].max == UNBOUNDED && is_single(re.nodes[first].left))
        while (single_matches(re.nodes[first].left, start))
          ++start;
    }
    return REG_NOMATCH;
  }

  // The whole match is group 0.
  LIBC_INLINE size_t group_count() const {
    return static_cast<size_t>(re.group_count) + 1;
  }
  LIBC_INLINE Span group(size_t i) const { return best[i]; }

private:
  struct Frame {
    enum Kind : int32_t {
      MATCH_NODE,  // Match `node`.
      CLOSE_GROUP, // Group number `node`, opened at `entered`, ends.
      REPEAT,      // Iteration `done` of `node`, begun at `entered`, ends.
      VISITED,     // Not a continuation: `node` was tried at `entered`.
      TRIED_ENDS,  // Not a continuation: see tried_from.
    } kind;
    int32_t node;
    int32_t cont;
    int32_t done;
    int32_t entered;
    // For TRIED_ENDS, what follows the repeat `node` was tried from each of
    // these positions. They are not part of what makes two frames equal.
    int32_t tried_from = 0;
    int32_t tried_to = -1;

    LIBC_INLINE bool operator==(const Frame &other) const {
      return kind == other.kind && node == other.node && cont == other.cont &&
             done == other.done && entered == other.entered;
    }
    LIBC_INLINE uint32_t hash() const {
      uint32_t h = static_cast<uint32_t>(kind);
      const int32_t parts[] = {node, cont, done, entered};
      for (int32_t part : parts) {
        h = (h ^ static_cast<uint32_t>(part)) * 0x9e3779b1u;
        h ^= h >> 15;
      }
      return h;
    }
  };

  struct State {
    int32_t node;
    int32_t pos;
    int32_t cont;
  };

  // Another way to go on, from every position from `state.pos` down to
  // `lowest`.
  struct Choice {
    State state;
    int32_t lowest;
    size_t undo_size;
  };

  struct Undo {
    uint32_t group;
    Span span;
  };

  // Patterns with back-references can take exponential time. A long text
  // needs some steps for each position, so those come on top.
  static constexpr uint64_t MAX_BACKTRACKS = 4000000;
  static constexpr uint64_t BACKTRACKS_PER_POSITION = 64;
  static constexpr size_t MAX_FRAMES = size_t(1) << 22;
  // Frames are only needed for one start. Those of earlier ones save time, so
  // they are kept until there are this many, and also this many times what
  // one start added at most. Making them again is then cheap.
  static constexpr size_t MIN_KEPT_FRAMES = size_t(1) << 10;
  static constexpr size_t KEPT_STARTS = 16;

  LIBC_INLINE unsigned char fold(unsigned char c) const {
    return icase ? static_cast<unsigned char>(
                       internal::tolower(static_cast<char>(c)))
                 : c;
  }

  LIBC_INLINE unsigned char at(int32_t pos) const {
    return static_cast<unsigned char>(text[pos]);
  }

  LIBC_INLINE bool at_line_start(int32_t pos) const {
    if (pos == 0)
      return !notbol;
    return newline && text[pos - 1] == '\n';
  }

  LIBC_INLINE bool at_line_end(int32_t pos) const {
    if (pos == length)
      return !noteol;
    return newline && text[pos] == '\n';
  }

  // Whether the node always matches exactly one character.
  LIBC_INLINE bool is_single(int32_t node) const {
    if (node == NONE)
      return false;
    const Op op = re.nodes[node].op;
    return op == Op::Char || op == Op::Any || op == Op::Class;
  }

  LIBC_INLINE bool single_matches(int32_t node, int32_t pos) const {
    if (pos >= length)
      return false;
    const Node &n = re.nodes[node];
    if (n.op == Op::Char)
      return fold(at(pos)) == fold(n.ch);
    if (n.op == Op::Class)
      return re.classes[n.index].has(at(pos));
    // '.' does not match a newline when REG_NEWLINE is set.
    return !(newline && text[pos] == '\n');
  }

  LIBC_INLINE bool grow_slots() {
    const size_t wanted = slot_count == 0 ? 64 : slot_count * 2;
    auto *grown = static_cast<uint32_t *>(::malloc(wanted * sizeof(uint32_t)));
    if (grown == nullptr)
      return false;
    for (size_t i = 0; i < wanted; ++i)
      grown[i] = 0;
    for (size_t i = 0; i < frames.size(); ++i) {
      size_t slot = frames[i].hash() & (wanted - 1);
      while (grown[slot] != 0)
        slot = (slot + 1) & (wanted - 1);
      grown[slot] = static_cast<uint32_t>(i + 1);
    }
    ::free(slots);
    slots = grown;
    slot_count = wanted;
    return true;
  }

  LIBC_INLINE void forget_frames() {
    frames.clear();
    for (size_t i = 0; i < slot_count; ++i)
      slots[i] = 0;
  }

  // The index of the frame, which is added if it is new.
  LIBC_INLINE int32_t intern(const Frame &frame, bool &is_new) {
    is_new = false;
    if (frames.size() >= MAX_FRAMES ||
        (2 * (frames.size() + 1) > slot_count && !grow_slots())) {
      out_of_space = true;
      return NONE;
    }
    size_t slot = frame.hash() & (slot_count - 1);
    for (; slots[slot] != 0; slot = (slot + 1) & (slot_count - 1))
      if (frames[slots[slot] - 1] == frame)
        return static_cast<int32_t>(slots[slot] - 1);
    if (!frames.push(frame)) {
      out_of_space = true;
      return NONE;
    }
    slots[slot] = static_cast<uint32_t>(frames.size());
    is_new = true;
    return static_cast<int32_t>(frames.size() - 1);
  }

  LIBC_INLINE int32_t intern(const Frame &frame) {
    bool is_new;
    return intern(frame, is_new);
  }

  LIBC_INLINE bool seen_before(const State &now, int32_t done) {
    if (has_backref)
      return false;
    bool is_new;
    intern(Frame{Frame::VISITED, now.node, now.cont, done, now.pos}, is_new);
    return !is_new;
  }

  LIBC_INLINE void add_choice(const State &state, int32_t lowest) {
    if (!choices.push(Choice{state, lowest, undos.size()}))
      out_of_space = true;
  }

  LIBC_INLINE void set_group(uint32_t group, Span span) {
    if (!undos.push(Undo{group, groups[group]}))
      out_of_space = true;
    groups[group] = span;
  }

  // Goes back to the latest choice. Returns false if there is none left.
  LIBC_INLINE bool backtrack(State &now) {
    if (choices.size() == 0)
      return false;
    if (has_backref && ++backtracks > backtrack_limit) {
      out_of_space = true;
      return false;
    }
    Choice &choice = choices.back();
    now = choice.state;
    while (undos.size() > choice.undo_size) {
      groups[undos.back().group] = undos.back().span;
      undos.pop();
    }
    if (choice.state.pos > choice.lowest)
      --choice.state.pos;
    else
      choices.pop();
    return true;
  }

  LIBC_INLINE int match_at(int32_t start) {
    for (size_t i = 0; i < group_count(); ++i)
      groups[i] = Span();
    choices.clear();
    undos.clear();
    most_added = cpp::max(most_added, frames.size() - frames_before);
    if (frames.size() > cpp::max(MIN_KEPT_FRAMES, KEPT_STARTS * most_added))
      forget_frames();
    frames_before = frames.size();
    backtrack_limit =
        MAX_BACKTRACKS + BACKTRACKS_PER_POSITION * static_cast<uint64_t>(start);

    bool found = false;
    State now{re.root, start, NONE};
    for (;;) {
      bool ok;
      if (now.node == NONE && now.cont == NONE) {
        if (!found || now.pos > best[0].end) {
          found = true;
          for (size_t i = 1; i < group_count(); ++i)
            best[i] = groups[i];
          best[0] = Span{start, now.pos};
        }
        if (any_length || now.pos == length)
          return 0;
        ok = false;
      } else {
        ok = now.node == NONE ? resume(now) : step(now);
      }
      if (!ok && !out_of_space && !backtrack(now) && !out_of_space)
        return found ? 0 : REG_NOMATCH;
      if (out_of_space)
        return REG_ESPACE;
    }
  }

  // Goes on with the first frame. Returns false if it cannot match.
  LIBC_INLINE bool resume(State &now) {
    const Frame frame = frames[now.cont];
    now.cont = frame.cont;
    switch (frame.kind) {
    case Frame::MATCH_NODE:
      now.node = frame.node;
      return true;
    case Frame::CLOSE_GROUP:
      set_group(static_cast<uint32_t>(frame.node),
                Span{frame.entered, now.pos});
      return true;
    case Frame::REPEAT:
      // An iteration that consumed nothing cannot repeat. It still counts
      // towards the minimum, since the rest could match nothing too. Once
      // earlier iterations have reached the minimum it adds nothing, and the
      // captures stay with the last iteration that consumed something.
      if (now.pos == frame.entered)
        return frame.done <= 1 || frame.done - 1 < re.nodes[frame.node].min;
      now.node = frame.node;
      return repeat(now, frame.done);
    case Frame::VISITED:
    case Frame::TRIED_ENDS:
      break;
    }
    return false;
  }

  // Matches the current node. Returns false if it does not match.
  LIBC_INLINE bool step(State &now) {
    const Node &n = re.nodes[now.node];
    switch (n.op) {
    case Op::Empty:
      break;

    case Op::Char:
    case Op::Any:
    case Op::Class:
      if (!single_matches(now.node, now.pos))
        return false;
      ++now.pos;
      break;

    case Op::Bol:
      if (!at_line_start(now.pos))
        return false;
      break;

    case Op::Eol:
      if (!at_line_end(now.pos))
        return false;
      break;

    case Op::Concat:
      now.cont = intern(Frame{Frame::MATCH_NODE, n.right, now.cont, 0, 0});
      now.node = n.left;
      return true;

    case Op::Alt:
      if (seen_before(now, 0))
        return false;
      add_choice(State{n.right, now.pos, now.cont}, now.pos);
      now.node = n.left;
      return true;

    case Op::Group:
      now.cont = intern(Frame{Frame::CLOSE_GROUP, static_cast<int32_t>(n.index),
                              now.cont, 0, now.pos});
      now.node = n.left;
      return true;

    case Op::Repeat:
      return is_single(n.left) ? repeat_single(now) : repeat(now, 0);

    case Op::Backref: {
      if (n.index >= group_count() || groups[n.index].start < 0)
        return false;
      const Span span = groups[n.index];
      const int32_t size = span.end - span.start;
      if (size > length - now.pos)
        return false;
      for (int32_t i = 0; i < size; ++i)
        if (fold(at(now.pos + i)) != fold(at(span.start + i)))
          return false;
      now.pos += size;
      break;
    }
    }
    now.node = NONE;
    return true;
  }

  // One more iteration if there may be one, and otherwise what follows.
  LIBC_INLINE bool repeat(State &now, int32_t done) {
    const Node &n = re.nodes[now.node];
    const bool enough = done >= n.min;
    if (n.max != UNBOUNDED && done >= n.max) {
      now.node = NONE;
      return enough;
    }
    if (seen_before(now, done))
      return false;
    if (enough)
      add_choice(State{NONE, now.pos, now.cont}, now.pos);
    // Past the minimum the count no longer matters if there is no maximum.
    int32_t next = done + 1;
    if (n.max == UNBOUNDED)
      next = cpp::min(next, cpp::max(n.min, int32_t(1)) + 1);
    now.cont = intern(Frame{Frame::REPEAT, now.node, now.cont, next, now.pos});
    now.node = n.left;
    return true;
  }

  // Takes as many characters as there are, and gives them back one at a time.
  LIBC_INLINE bool repeat_single(State &now) {
    const Node &n = re.nodes[now.node];

    // What follows does not depend on where the repeat began, so it is tried
    // once from each position. Without this, every further "x*" in a pattern
    // would multiply the time by the length of the text.
    int32_t memo = NONE;
    int32_t tried_from = 0;
    int32_t tried_to = -1;
    if (!has_backref) {
      memo = intern(Frame{Frame::TRIED_ENDS, now.node, now.cont, 0, 0});
      if (memo == NONE)
        return false;
      tried_from = frames[memo].tried_from;
      tried_to = frames[memo].tried_to;
    }

    // Inside characters that an earlier repeat took, all is known already.
    if (n.max == UNBOUNDED && now.pos + n.min >= tried_from &&
        now.pos + n.min <= tried_to)
      return false;

    int32_t end = now.pos;
    while ((n.max == UNBOUNDED || end - now.pos < n.max) &&
           single_matches(n.left, end)) {
      ++end;
      // An earlier repeat began here and found how far the characters go.
      if (n.max == UNBOUNDED && tried_from <= tried_to &&
          end == tried_from - n.min) {
        end = tried_to;
        break;
      }
    }
    if (end - now.pos < n.min)
      return false;
    const int32_t lowest = now.pos + n.min;

    if (memo != NONE) {
      if (lowest >= tried_from && end <= tried_to)
        return false;
      if (lowest < tried_from && end >= tried_from - 1 && end <= tried_to) {
        end = tried_from - 1;
        frames[memo].tried_from = lowest;
      } else {
        frames[memo].tried_from = lowest;
        frames[memo].tried_to = end;
      }
    }

    now = State{NONE, end, now.cont};
    if (end > lowest)
      add_choice(State{NONE, end - 1, now.cont}, lowest);
    return true;
  }

  const Compiled &re;
  const char *text;
  int32_t length;
  bool notbol;
  bool noteol;
  bool icase;
  bool newline;
  bool any_length; // The caller only asks whether there is a match.
  bool has_backref = false;
  bool out_of_space = false;
  size_t frames_before = 0; // How many there were at the current start.
  size_t most_added = 0;    // The most that any start added.
  uint64_t backtracks = 0;
  uint64_t backtrack_limit = MAX_BACKTRACKS;
  Span *groups = nullptr;
  Span *best = nullptr;
  Stack<Frame> frames;
  uint32_t *slots = nullptr; // A hash table of indices into frames, plus one.
  size_t slot_count = 0;
  Stack<Choice> choices;
  Stack<Undo> undos;
};

} // namespace regex
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_REGEX_REGEX_MATCHER_H
