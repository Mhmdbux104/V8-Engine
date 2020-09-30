// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_NFA_INTERPRETER_H_
#define V8_REGEXP_EXPERIMENTAL_NFA_INTERPRETER_H_

#include "src/base/optional.h"
#include "src/regexp/experimental/bit-set.h"
#include "src/regexp/experimental/experimental-bytecode.h"
#include "src/utils/vector.h"
#include "src/zone/zone-allocator.h"
#include "src/zone/zone-list.h"

namespace v8 {
namespace internal {

class NfaMachine {
 public:
  NfaMachine(Vector<const RegExpInstruction> bytecode,
             int register_count_per_match, Zone* zone);

  void Reset(uc32 prev_context_char);
  bool FeedInput(uc32 c, int current_pos);
  bool FeedContext(uc32 c, int current_pos);
  bool HasMatch() const;
  void WriteMatchRegisters(Vector<int> output_registers);

  static constexpr uc32 kBeforeSentinel = String::kMaxCodePoint + 1;
  static constexpr uc32 kAfterSentinel = String::kMaxCodePoint + 2;

 private:
  // The state of a "thread" executing experimental regexp bytecode.  (Not to
  // be confused with an OS thread.)
  struct InterpreterThread {
    // This thread's program counter, i.e. the index within `bytecode_` of the
    // next instruction to be executed.
    int pc;
    // Pointer to the array of registers, which is always size
    // `register_count_per_match_`.  Should be deallocated with
    // `register_array_allocator_`.
    int* register_array_begin;
  };

  Vector<int> GetRegisterArray(InterpreterThread);
  int* NewRegisterArrayUninitialized();
  int* NewRegisterArray(int fill_value);
  void FreeRegisterArray(int* register_array_begin);
  void DestroyThread(InterpreterThread);
  void RunActiveThread(InterpreterThread, uc32, bool is_context,
                       int current_pos);
  void RunActiveThreads(uc32, bool is_context, int current_pos);
  bool FeedImpl(uc32 c, bool is_context, int current_pos);

  const Vector<const RegExpInstruction> bytecode_;
  // Number of registers used per thread.
  const int register_count_per_match_;

  int input_index_;
  uc32 prev_char_;

  DynamicBitSet pc_processed_;

  ZoneList<InterpreterThread> current_threads_;

  ZoneList<InterpreterThread> next_threads_;

  // RecyclingZoneAllocator maintains a linked list through freed allocations
  // for reuse if possible.
  RecyclingZoneAllocator<int> register_array_allocator_;

  // The register array of the best match found so far during the current
  // search.  If several threads ACCEPTed, then this will be the register array
  // of the accepting thread with highest priority.  Should be deallocated with
  // `register_array_allocator_`.
  base::Optional<Vector<int>> best_match_registers_;

  Zone* zone_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_NFA_INTERPRETER_H_
