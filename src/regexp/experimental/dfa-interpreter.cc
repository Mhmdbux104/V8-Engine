// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/dfa-interpreter.h"

#include <algorithm>
#include <functional>

#include "src/base/optional.h"
#include "src/regexp/experimental/bit-set.h"
#include "src/regexp/experimental/char-equivalence.h"
#include "src/regexp/experimental/experimental.h"
#include "src/strings/char-predicates-inl.h"
#include "src/zone/zone-allocator.h"
#include "src/zone/zone-list-inl.h"

namespace v8 {
namespace internal {

using NfaState = int32_t;

struct DfaState {
  std::vector<NfaState> nfa_states;
  bool is_accepting;
};

std::ostream& operator<<(std::ostream& os, const DfaState& dfa_state) {
  for (NfaState s : dfa_state.nfa_states) {
    os << s << " ";
  }
  os << (dfa_state.is_accepting ? "accepting" : "not accepting");
  return os;
}

bool operator==(const DfaState& lhs, const DfaState& rhs) {
  return lhs.is_accepting == rhs.is_accepting &&
         lhs.nfa_states == rhs.nfa_states;
}

}  // namespace internal
}  // namespace v8

namespace {

std::size_t hash_combine(std::size_t a, std::size_t b) {
  return a ^ (b + 0x9e3779b9 + (a << 6) + (a >> 2));
}

}  // namespace

namespace std {

template <>
struct hash<v8::internal::DfaState> {
  size_t operator()(const v8::internal::DfaState& dfa_state) const {
    size_t result = 0;
    for (int32_t pc : dfa_state.nfa_states) {
      result = hash_combine(result, hash_int(pc));
    }
    result = hash_combine(result, hash_bool(dfa_state.is_accepting));
    return result;
  }

  hash<int32_t> hash_int;
  hash<bool> hash_bool;
};

}  // namespace std

namespace v8 {
namespace internal {

using DfaStatePtr = uint32_t;

constexpr DfaStatePtr kDfaStatePtrAccept = 1 << 31;
constexpr DfaStatePtr kDfaStatePtrQuit = 1 << 30;
constexpr DfaStatePtr kDfaStatePtrUnknown = kDfaStatePtrQuit - 1;
constexpr DfaStatePtr kDfaStatePtrMax = kDfaStatePtrUnknown - 1;

template <class Character>
class DfaInterpreter {
 public:
  DfaInterpreter(Vector<const RegExpInstruction> bytecode,
                 RegExpOrientation search_direction,
                 MatchPreference match_preference,
                 Vector<const Character> input, int32_t begin_index,
                 int32_t end_index)
      : bytecode_(bytecode),
        search_direction_(search_direction),
        match_preference_(match_preference),
        input_(input),
        begin_index_(begin_index),
        end_index_(end_index),
        pc_processed_(bytecode.length()) {
    bool k = std::is_same<Character, uint8_t>::value;
    DCHECK(k);

    DCHECK(!bytecode_.empty());
    DCHECK_GE(begin_index_, 0);
    DCHECK_GE(end_index_, begin_index_);
    DCHECK_LE(end_index_, input.length());

    switch (search_direction) {
      case RegExpOrientation::FORWARD:
        input_index_ = begin_index_;
        break;
      case RegExpOrientation::BACKWARD:
        input_index_ = end_index_ - 1;
        break;
    }

    CharacterEquivalence char_equiv;
    for (RegExpInstruction inst : bytecode) {
      if (inst.opcode == RegExpInstruction::CONSUME_RANGE) {
        CharacterRange r = CharacterRange::Range(
            inst.payload.consume_range.min, inst.payload.consume_range.max);
        char_equiv.AddDistinguishedRange(r);
      }
    }
    byte_class_table_ = char_equiv.TabulateBytes();

    byte_class_num_ = 0;
    for (unsigned int byte_class : byte_class_table_) {
      byte_class_num_ = std::max(byte_class_num_, byte_class + 1);
    }
  }

  void RunActiveThread(int32_t pc, DfaState& result) {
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

  // Compute a DfaState by following epsilon transitions starting from
  // active_threads_.
  DfaState ComputeDfaState() {
    DfaState result{std::vector<int32_t>(), false};

    pc_processed_.reset();
    while (!active_threads_.empty()) {
      NfaState s = active_threads_.back();
      active_threads_.pop_back();
      RunActiveThread(s, result);
    }

    return result;
  }

  // Compute a DfaStatePtr by following epsilon transitions starting from
  // active_threads_.
  DfaStatePtr CacheDfaState() {
    DCHECK_LE(dfa_states_.size(), kDfaStatePtrMax);
    const DfaStatePtr next_dfa_state_ptr =
        static_cast<DfaStatePtr>(dfa_states_.size());

    decltype(dfa_state_ptrs_.begin()) it;
    bool was_inserted;

    std::tie(it, was_inserted) =
        dfa_state_ptrs_.emplace(ComputeDfaState(), next_dfa_state_ptr);

    DfaStatePtr result = it->second;
    const DfaState& state = it->first;

    std::cout << "Caching at position " << input_index_ << " DFA state "
              << state << std::endl;

    if (was_inserted) {
      std::cout << "  was inserted" << std::endl;
      DCHECK_EQ(result, dfa_states_.size());
      dfa_states_.push_back(&state);
      dfa_transitions_.push_back(
          std::vector<DfaStatePtr>(byte_class_num_, kDfaStatePtrUnknown));
    } else {
      std::cout << "  cache hit" << std::endl;
    }

    if (state.is_accepting) {
      result |= kDfaStatePtrAccept;
    }

    if (state.nfa_states.empty()) {
      result |= kDfaStatePtrQuit;
    }

    if (match_preference_ == MatchPreference::SHORTEST && state.is_accepting) {
      result |= kDfaStatePtrQuit;
    }

    return result;
  }

  void FindNextMatch() {
    best_match_end_ = base::nullopt;

    active_threads_.clear();
    active_threads_.push_back(0);

    DfaStatePtr next_state_ptr = CacheDfaState();
    DfaStatePtr prev_state_ptr;

    while (true) {
      while (begin_index_ <= input_index_ && input_index_ < end_index_ &&
             next_state_ptr <= kDfaStatePtrMax) {
        Character input_char = input_[input_index_];
        std::cout << "Main loop at " << input_index_ << std::endl;
        input_index_ += static_cast<int>(search_direction_);
        DCHECK_LT(next_state_ptr, dfa_transitions_.size());
        prev_state_ptr = next_state_ptr;
        next_state_ptr =
            dfa_transitions_[next_state_ptr][byte_class_table_[input_char]];
      }

      if (next_state_ptr == kDfaStatePtrUnknown) {
        const DfaState& prev_state = *(dfa_states_[prev_state_ptr]);

        Character input_char =
            input_[input_index_ - static_cast<int>(search_direction_)];
        std::cout << "Previous input char: " << input_char << std::endl;

        active_threads_.clear();
        for (auto rit = prev_state.nfa_states.rbegin();
             rit != prev_state.nfa_states.rend(); ++rit) {
          NfaState nfa_state = *rit;
          RegExpInstruction inst = bytecode_[nfa_state];

          DCHECK_EQ(inst.opcode, RegExpInstruction::CONSUME_RANGE);
          RegExpInstruction::Uc16Range range = inst.payload.consume_range;

          if (input_char >= range.min && input_char <= range.max) {
            std::cout << "Continuing from nfa state " << nfa_state << std::endl;
            ++nfa_state;
            active_threads_.push_back(nfa_state);
          } else {
            std::cout << "Not continuing from nfa state " << nfa_state
                      << std::endl;
          }
        }
        next_state_ptr = CacheDfaState();

        dfa_transitions_[prev_state_ptr][byte_class_table_[input_char]] =
            next_state_ptr;
        continue;
      }

      if (next_state_ptr & kDfaStatePtrAccept) {
        std::cout << "Recording match end" << std::endl;
        best_match_end_ = input_index_;
        next_state_ptr = next_state_ptr & (~kDfaStatePtrAccept);
        continue;
      }

      if (!(begin_index_ <= input_index_ && input_index_ < end_index_)) {
        return;
      }

      if (next_state_ptr & kDfaStatePtrQuit) {
        std::cout << "Quitting" << std::endl;
        return;
      }

      UNREACHABLE();
    }
  }

 private:
  const Vector<const RegExpInstruction> bytecode_;

  RegExpOrientation search_direction_;

  MatchPreference match_preference_;

  const Vector<const Character> input_;
  int begin_index_;
  int end_index_;
  int input_index_;

  std::vector<std::vector<DfaStatePtr>> dfa_transitions_;
  std::unordered_map<DfaState, DfaStatePtr> dfa_state_ptrs_;
  // *(dfa_states[ptr]) is the DfaState that a DfaStatePtr ptr points to.
  std::vector<const DfaState*> dfa_states_;

  DynamicBitSet pc_processed_;

  std::vector<NfaState> active_threads_;

  unsigned int byte_class_num_;

  std::vector<uint8_t> byte_class_table_;

 public:
  base::Optional<int> best_match_end_;
};

base::Optional<int> RegExpDfaInterpreter::FindMatchEndOneByte(
    Vector<const RegExpInstruction> bytecode,
    RegExpOrientation search_direction, MatchPreference match_preference,
    Vector<const uint8_t> input, int begin_index, int end_index) {
  DfaInterpreter<uint8_t> interpreter(bytecode, search_direction,
                                      match_preference, input, begin_index,
                                      end_index);
  interpreter.FindNextMatch();
  return interpreter.best_match_end_;
}

bool RegExpDfaInterpreter::CanHandle(Vector<const RegExpInstruction> bytecode) {
  return std::all_of(bytecode.begin(), bytecode.end(),
                     [](RegExpInstruction inst) {
                       return inst.opcode != RegExpInstruction::ASSERTION;
                     });
}

}  // namespace internal
}  // namespace v8
