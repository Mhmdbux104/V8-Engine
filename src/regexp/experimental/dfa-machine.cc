// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/dfa-machine.h"

#include <algorithm>
#include <functional>

#include "src/base/optional.h"
#include "src/regexp/experimental/bit-set.h"
#include "src/regexp/experimental/char-classes.h"
#include "src/regexp/experimental/experimental.h"
#include "src/strings/char-predicates-inl.h"
#include "src/zone/zone-allocator.h"
#include "src/zone/zone-list-inl.h"

namespace v8 {
namespace internal {

constexpr DfaStatePtr kDfaStatePtrAccept = 1 << 31;
constexpr DfaStatePtr kDfaStatePtrQuit = 1 << 30;
constexpr DfaStatePtr kDfaStatePtrUnknown = kDfaStatePtrQuit - 1;
constexpr DfaStatePtr kDfaStatePtrMax = kDfaStatePtrUnknown - 1;
constexpr DfaStatePtr kDfaStatePtrMask = kDfaStatePtrUnknown;

template <class Character>
DfaMachine<Character>::DfaMachine(Vector<const RegExpInstruction> bytecode,
                                  MatchPreference match_preference)
    : bytecode_(bytecode),
      match_preference_(match_preference),
      pc_processed_(bytecode.length()) {
  CharClasses<Character> classes;
  for (RegExpInstruction inst : bytecode) {
    if (inst.opcode == RegExpInstruction::CONSUME_RANGE) {
      RegExpInstruction::Uc16Range r = inst.payload.consume_range;
      classes.AddBoundary(r.min);
      classes.AddBoundary(static_cast<uc32>(r.max) + 1);
    }
  }

  char_class_table_ = classes.TabulateClasses();
  char_class_num_ = static_cast<int>(char_class_table_.back()) + 1;
}

template <class Character>
void DfaMachine<Character>::RunActiveThread(int32_t pc, DfaState& result) {
  while (true) {
    if (pc_processed_.test(pc)) return;
    pc_processed_.set(pc);

    RegExpInstruction inst = bytecode_[pc];
    switch (inst.opcode) {
      case RegExpInstruction::CONSUME_RANGE:
        result.nfa_states.push_back(pc);
        return;
      case RegExpInstruction::ASSERTION:
        UNREACHABLE();
      case RegExpInstruction::FORK:
        active_threads_.push_back(inst.payload.pc);
        ++pc;
        break;
      case RegExpInstruction::JMP:
        pc = inst.payload.pc;
        break;
      case RegExpInstruction::ACCEPT:
        result.is_accepting = true;
        switch (match_preference_) {
          case MatchPreference::SHORTEST:
          case MatchPreference::PRIORITY:
            active_threads_.clear();
            break;
          case MatchPreference::LONGEST:
            break;
        }
        return;
      case RegExpInstruction::SET_REGISTER_TO_CP:
        ++pc;
        break;
      case RegExpInstruction::CLEAR_REGISTER:
        ++pc;
        break;
    }
  }
}

template <class Character>
DfaState DfaMachine<Character>::ComputeDfaState() {
  DfaState result{std::vector<int32_t>(), false};

  pc_processed_.reset();
  while (!active_threads_.empty()) {
    NfaState s = active_threads_.back();
    active_threads_.pop_back();
    RunActiveThread(s, result);
  }

  return result;
}

template <class Character>
DfaStatePtr DfaMachine<Character>::CacheDfaState() {
  decltype(dfa_state_ptrs_.begin()) it;
  bool was_inserted;
  DCHECK_LE(dfa_states_.size(), kDfaStatePtrMax);
  std::tie(it, was_inserted) = dfa_state_ptrs_.emplace(
      ComputeDfaState(), static_cast<DfaStatePtr>(dfa_states_.size()));

  DfaStatePtr ptr = it->second;
  const DfaState& state = it->first;

  if (was_inserted) {
    DCHECK_EQ(ptr, dfa_states_.size());
    DCHECK_EQ(dfa_transitions_.size(), ptr * char_class_num_);

    dfa_states_.push_back(&state);
    dfa_transitions_.resize(dfa_transitions_.size() + char_class_num_,
                            kDfaStatePtrUnknown);
  }

  if (state.is_accepting) {
    ptr |= kDfaStatePtrAccept;
  }

  if (state.nfa_states.empty()) {
    ptr |= kDfaStatePtrQuit;
  }

  if (match_preference_ == MatchPreference::SHORTEST && state.is_accepting) {
    ptr |= kDfaStatePtrQuit;
  }

  return ptr;
}

template <class Character>
void DfaMachine<Character>::Reset(uc32 prev_context_char) {
  active_threads_.clear();
  active_threads_.push_back(0);
  curr_state_ptr_ = CacheDfaState();
}

template <class Character>
void DfaMachine<Character>::ComputeCurrentDfaState() {
  DCHECK_EQ(curr_state_ptr_, kDfaStatePtrUnknown);
  const DfaState& prev_state =
      *(dfa_states_[prev_state_ptr_ & kDfaStatePtrMask]);

  uc32 min_char = std::numeric_limits<Character>::min();
  uc32 max_char = std::numeric_limits<Character>::max();
  active_threads_.clear();
  for (auto rit = prev_state.nfa_states.rbegin();
       rit != prev_state.nfa_states.rend(); ++rit) {
    NfaState nfa_state = *rit;
    RegExpInstruction inst = bytecode_[nfa_state];

    DCHECK_EQ(inst.opcode, RegExpInstruction::CONSUME_RANGE);
    RegExpInstruction::Uc16Range range = inst.payload.consume_range;

    if (prev_input_char_ >= range.min && prev_input_char_ <= range.max) {
      min_char = std::max<uc32>(range.min, min_char);
      max_char = std::min<uc32>(range.max, max_char);
      ++nfa_state;
      active_threads_.push_back(nfa_state);
    } else {
      if (prev_input_char_ < range.min) {
        max_char = std::min<uc32>(max_char, range.min - 1);
      }
      if (prev_input_char_ > range.max) {
        min_char = std::max<uc32>(min_char, range.max + 1);
      }
    }
  }
  curr_state_ptr_ = CacheDfaState();
  uc32 min_class = char_class_table_[min_char];
  uc32 max_class = char_class_table_[max_char];
  for (uc32 c = min_class; c != max_class; ++c) {
    dfa_transitions_[(prev_state_ptr_ & kDfaStatePtrMask) * char_class_num_ +
                     c] = curr_state_ptr_;
  }
}

template <class Character>
bool DfaMachine<Character>::FeedInput(uc32 c, int current_pos) {
  Character curr_input_class = char_class_table_[c];

  while (true) {
    if (curr_state_ptr_ <= kDfaStatePtrMax) {
      prev_state_ptr_ = curr_state_ptr_;
      prev_input_char_ = c;
      curr_state_ptr_ = dfa_transitions_[curr_state_ptr_ * char_class_num_ +
                                         curr_input_class];
      return true;
    }

    if (curr_state_ptr_ & kDfaStatePtrAccept) {
      best_match_end_ = current_pos;
      curr_state_ptr_ = curr_state_ptr_ & (~kDfaStatePtrAccept);
      continue;
    }

    if (curr_state_ptr_ == kDfaStatePtrUnknown) {
      ComputeCurrentDfaState();
      continue;
    }

    DCHECK(curr_state_ptr_ & kDfaStatePtrQuit);
    return false;
  }
}

template <class Character>
bool DfaMachine<Character>::FeedContext(uc32 c, int current_pos) {
  if (curr_state_ptr_ == kDfaStatePtrUnknown) ComputeCurrentDfaState();

  if (curr_state_ptr_ & kDfaStatePtrAccept) {
    best_match_end_ = current_pos;
    curr_state_ptr_ = curr_state_ptr_ & (~kDfaStatePtrAccept);
  }

  if (curr_state_ptr_ & kDfaStatePtrQuit) return false;

  return true;
}

template <class Character>
base::Optional<int> DfaMachine<Character>::MatchEnd() const {
  return best_match_end_;
}

template <class Character>
bool DfaMachine<Character>::CanHandle(
    Vector<const RegExpInstruction> bytecode) {
  return std::all_of(bytecode.begin(), bytecode.end(),
                     [](RegExpInstruction inst) {
                       return inst.opcode != RegExpInstruction::ASSERTION;
                     });
}

template class DfaMachine<uint8_t>;
template class DfaMachine<uc16>;

}  // namespace internal
}  // namespace v8
