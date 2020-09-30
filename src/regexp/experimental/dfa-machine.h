// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_DFA_MACHINE_H_
#define V8_REGEXP_EXPERIMENTAL_DFA_MACHINE_H_

#include "src/regexp/experimental/bit-set.h"
#include "src/regexp/experimental/experimental-bytecode.h"
#include "src/utils/vector.h"

namespace v8 {
namespace internal {

enum class MatchPreference {
  SHORTEST,
  LONGEST,
  PRIORITY,
};

// TODO(mbid): Move into DfaMachine; this makes it difficult to specialize
// std::hash for DfaState though.
using NfaState = int32_t;
struct DfaState {
  std::vector<NfaState> nfa_states;
  bool is_accepting;
};
using DfaStatePtr = uint32_t;

inline bool operator==(const DfaState& lhs, const DfaState& rhs) {
  return lhs.is_accepting == rhs.is_accepting &&
         lhs.nfa_states == rhs.nfa_states;
}

inline std::size_t hash_combine(std::size_t a, std::size_t b) {
  return a ^ (b + 0x9e3779b9 + (a << 6) + (a >> 2));
}

}  // namespace internal
}  // namespace v8

namespace std {

template <>
struct hash<v8::internal::DfaState> {
  size_t operator()(const v8::internal::DfaState& dfa_state) const {
    size_t result = 0;
    for (int32_t pc : dfa_state.nfa_states) {
      result = v8::internal::hash_combine(result, hash_int(pc));
    }
    result =
        v8::internal::hash_combine(result, hash_bool(dfa_state.is_accepting));
    return result;
  }

  hash<int32_t> hash_int;
  hash<bool> hash_bool;
};

}  // namespace std

namespace v8 {
namespace internal {

template <class Character>
class DfaMachine {
 public:
  DfaMachine(Vector<const RegExpInstruction> bytecode,
             MatchPreference match_preference);

  void Reset(uc32 prev_context_char);
  bool FeedInput(uc32 c, int current_pos);
  bool FeedContext(uc32 c, int current_pos);
  base::Optional<int> MatchEnd() const;

  static bool CanHandle(Vector<const RegExpInstruction> bytecode);

 private:
  void RunActiveThread(NfaState pc, DfaState& result);
  DfaState ComputeDfaState();
  DfaStatePtr CacheDfaState();
  void ComputeCurrentDfaState();

  const Vector<const RegExpInstruction> bytecode_;

  MatchPreference match_preference_;

  std::vector<DfaStatePtr> dfa_transitions_;
  std::unordered_map<DfaState, DfaStatePtr> dfa_state_ptrs_;
  std::vector<const DfaState*> dfa_states_;

  DfaStatePtr curr_state_ptr_;
  DfaStatePtr prev_state_ptr_;
  Character prev_input_char_;

  DynamicBitSet pc_processed_;
  std::vector<NfaState> active_threads_;

  int char_class_num_;
  std::vector<Character> char_class_table_;

  base::Optional<int> best_match_end_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_DFA_MACHINE_H_
