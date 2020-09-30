// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/experimental-interpreter.h"

#include "src/regexp/experimental/dfa-machine.h"
#include "src/regexp/experimental/experimental.h"
#include "src/regexp/experimental/nfa-machine.h"

namespace v8 {
namespace internal {

namespace {

template <class Machine, class Character>
void RunForward(Machine& machine, Vector<const Character> input,
                int begin_index, int end_index) {
  uc32 before_context_char =
      begin_index == 0 ? NfaMachine::kBeforeSentinel : input[begin_index - 1];
  machine.Reset(before_context_char);

  for (int i = begin_index; i != end_index; ++i) {
    if (!machine.FeedInput(input[i], i)) return;
  }

  uc32 after_context_char = end_index == input.length()
                                ? NfaMachine::kAfterSentinel
                                : input[end_index];
  machine.FeedContext(after_context_char, end_index);
}

template <class Machine, class Character>
void RunBackward(Machine& machine, Vector<const Character> input,
                 int rbegin_index, int rend_index) {
  uc32 after_context_char = rbegin_index + 1 == input.length()
                                ? NfaMachine::kAfterSentinel
                                : input[rbegin_index + 1];
  machine.Reset(after_context_char);

  for (int i = rbegin_index; i != rend_index; --i) {
    if (!machine.FeedInput(input[i], i)) return;
  }

  uc32 before_context_char =
      rend_index < 0 ? NfaMachine::kBeforeSentinel : input[rend_index];
  machine.FeedContext(before_context_char, rend_index);
}

}  // namespace

template <class Character>
base::Optional<int> NextStart(int match_begin, int match_end,
                              Vector<const Character> input) {
  if (match_begin != match_end) {
    return match_end;
  } else if (match_end == input.length()) {
    return base::nullopt;
  } else {
    return match_end + 1;

    // TODO(mbid,v8:10765): If we're in unicode mode, we have to advance to
    // the next codepoint, not to the next code unit. See also
    // `RegExpUtils::AdvanceStringIndex`.
    STATIC_ASSERT(!ExperimentalRegExp::kSupportsUnicode);
  }
}

template <class Character>
int ExperimentalInterpreter<Character>::FindMatchesDfa(
    Vector<const RegExpInstruction> forward_bytecode,
    Vector<const RegExpInstruction> backward_bytecode,
    Vector<const Character> input, int start_index, int32_t* output_registers,
    int output_register_count) {
  DfaMachine<Character> forward_machine(forward_bytecode,
                                        MatchPreference::PRIORITY);
  DfaMachine<Character> backward_machine(backward_bytecode,
                                         MatchPreference::LONGEST);

  const int max_match_num = output_register_count / 2;

  int match_num = 0;
  while (match_num != max_match_num) {
    RunForward(forward_machine, input, start_index, input.length());
    base::Optional<int> match_end = forward_machine.MatchEnd();
    if (!match_end.has_value()) {
      break;
    }
    ++match_num;

    RunBackward(backward_machine, input, *match_end - 1, start_index - 1);
    base::Optional<int> match_rend = backward_machine.MatchEnd();
    DCHECK(match_rend.has_value());
    int match_begin = *match_rend + 1;
    output_registers[0] = match_begin;
    output_registers[1] = *match_end;
    output_registers += 2;

    base::Optional<int> next_start_index =
        NextStart(match_begin, *match_end, input);
    if (!next_start_index.has_value()) break;
    start_index = *next_start_index;
  }
  return match_num;
}

template <class Character>
int ExperimentalInterpreter<Character>::FindMatchesNfa(
    Vector<const RegExpInstruction> bytecode, int register_count_per_match,
    Vector<const Character> input, int start_index, int32_t* output_registers,
    int output_register_count, Zone* zone) {
  NfaMachine machine(bytecode, register_count_per_match, zone);

  const int max_match_num = output_register_count / register_count_per_match;

  int match_num = 0;
  while (match_num != max_match_num) {
    RunForward(machine, input, start_index, input.length());
    if (!machine.HasMatch()) break;
    ++match_num;

    Vector<int> regs(output_registers, register_count_per_match);
    output_registers += register_count_per_match;

    machine.WriteMatchRegisters(regs);

    int match_begin = regs[0];
    int match_end = regs[1];
    base::Optional<int> next_start_index =
        NextStart(match_begin, match_end, input);
    if (!next_start_index.has_value()) break;
    start_index = *next_start_index;
  }
  return match_num;
}

template class ExperimentalInterpreter<uint8_t>;
template class ExperimentalInterpreter<uc16>;

}  // namespace internal
}  // namespace v8
