// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/carry-propagation-phase.h"

#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

// TODO(jkummerow): Write some high-level description of this phase.

// TODO(jkummerow): Extend to subtraction.

class CarryPropagation {
 public:
  CarryPropagation(Graph& graph, Zone* phase_zone)
      : graph_(graph), phase_zone_(phase_zone) {}

  void Run() {
    // First phase: discover any 3-input additions that would benefit from
    // knowing that one of their inputs is in range [0,1].
    for (Operation& op : graph_.AllOperations()) {
      if (op.opcode == Opcode::kWord64PairOp) {
        Word64PairOpOp& pairop = op.Cast<Word64PairOpOp>();
        if (pairop.kind == Word64PairOpOp::Kind::kAdd3) {
          Range range = ComputeRangeForAdd3(pairop);
          SetStoredRange(&pairop, range);
        }
      }
    }
    if (bailout_) return;
    // Second phase: walk any relevant Phi chains we discovered.
    while (!revisit_queue_.empty()) {
      Operation* op = GetOpToRevisit();
      Process(op);
    }
    if (bailout_) return;
    // Third phase: publish the results.
    for (auto [op, state] : states_) {
      if (op->opcode != Opcode::kWord64PairOp) continue;
      if (state.range != Range::kOne) continue;
      Word64PairOpOp& add3 = op->Cast<Word64PairOpOp>();
      DCHECK_EQ(add3.kind, Word64PairOpOp::Kind::kAdd3);
      add3.high_output_is_1bit = true;
    }
  }

 private:
  // The whole point of the exercise is to assign one of these values to each
  // Op under consideration.
  enum class Range : uint8_t { kUnset, kOne, kAny };

  // To accomplish that, we store one of these for every potentially interesting
  // Op in a side table.
  struct State {
    Range range{Range::kUnset};
    // The Op is currently present in the queue for revisitation.
    bool marked_for_revisit{false};
    // The Op has already registered itself as a user in all of its inputs.
    bool registered_as_user{false};
    // A mini inline growable vector.
    uint16_t num_uses{0};
    uint16_t allocated_uses{0};
    Operation** uses{nullptr};
  };

  // "Low-level" helper functions for dealing with {State}.

  bool HasRegisteredAsUser(Operation* op) {
    auto it = states_.find(op);
    if (it == states_.end()) return true;
    return it->second.registered_as_user;
  }
  void MarkHasRegisteredAsUser(Operation* op) {
    states_[op].registered_as_user = true;
  }
  void RegisterUse(Operation* used, Operation* user) {
    State& state = states_[used];
    if (state.num_uses == state.allocated_uses) {
      // Grow the uses list. Double the capacity every time.
      uint32_t new_capacity = state.allocated_uses * 2 + 2;
      // We don't care about pathological graphs with excessive numbers of
      // uses anyway.
      static constexpr uint32_t kMaxUses = 256;
      static_assert(kMaxUses <= std::numeric_limits<uint16_t>::max());
      if (new_capacity > kMaxUses) {
        bailout_ = true;
        return;
      }
      Operation** new_list =
          phase_zone_->AllocateArray<Operation*>(new_capacity);
      for (uint32_t i = 0; i < state.num_uses; i++) {
        new_list[i] = state.uses[i];
      }
      if (state.uses) {
        phase_zone_->DeleteArray(state.uses, state.allocated_uses);
      }
      state.allocated_uses = new_capacity;
      state.uses = new_list;
    }
    state.uses[state.num_uses++] = user;
  }

  void SetStoredRange(Operation* op, Range range) { states_[op].range = range; }
  Range GetStoredRange(Operation* op) {
    auto it = states_.find(op);
    if (it == states_.end()) return Range::kUnset;
    return it->second.range;
  }

  void MarkForRevisit(Operation* op) {
    State& state = states_[op];
    if (state.marked_for_revisit) return;
    state.marked_for_revisit = true;
    revisit_queue_.push_back(op);
  }
  Operation* GetOpToRevisit() {
    Operation* op = revisit_queue_.back();
    revisit_queue_.pop_back();
    states_[op].marked_for_revisit = false;
    return op;
  }

  // "High-level" helper functions for processing various operations.

  Range GetRange(Operation* op, Operation* user, bool must_register_user) {
    switch (op->opcode) {
      case Opcode::kConstant: {
        const ConstantOp& constant = op->Cast<ConstantOp>();
        if (constant.kind == ConstantOp::Kind::kWord64 &&
            constant.word64() <= 1) {
          return Range::kOne;
        }
        return Range::kAny;
      }
      case Opcode::kProjection: {
        // The only cases we currently detect are carry bits of other
        // wide-arithmetic operations.
        const ProjectionOp& projection = op->Cast<ProjectionOp>();
        if (projection.index != 1) return Range::kAny;
        Word64PairOpOp* pairop =
            graph_.Get(projection.input()).TryCast<Word64PairOpOp>();
        if (!pairop) return Range::kAny;
        // A 2-input addition produces at most one bit of carry.
        if (pairop->kind == Word64PairOpOp::Kind::kAdd) {
          DCHECK_EQ(1, projection.index);
          return Range::kOne;
        }
        // For a 3-input addition, pretend that the user is using the addition
        // directly.
        if (pairop->kind == Word64PairOpOp::Kind::kAdd3) {
          DCHECK_EQ(1, projection.index);
          return GetRange(pairop, user, must_register_user);
        }
        return Range::kAny;
      }
      case Opcode::kPhi: {
        if (must_register_user) RegisterUse(op, user);
        Range range = GetStoredRange(op);
        if (range == Range::kUnset) {
          // For to-be-determined Phis, be optimistic, and mark them for
          // a visit.
          SetStoredRange(op, Range::kOne);
          MarkForRevisit(op);
          return Range::kOne;
        }
        return range;
      }
      case Opcode::kWord64PairOp: {
        const Word64PairOpOp& pairop = op->Cast<Word64PairOpOp>();
        // We only care about 3-input addition here.
        if (pairop.kind != Word64PairOpOp::Kind::kAdd3) return Range::kAny;
        if (must_register_user) RegisterUse(op, user);
        Range range = GetStoredRange(op);
        if (range == Range::kUnset) {
          // For to-be-determined additions, be optimistic. We don't need to
          // mark them for revisitation; their inputs will do that when they
          // change.
          SetStoredRange(op, Range::kOne);
          return Range::kOne;
        }
        return range;
      }
      default:
        return Range::kAny;
    }
  }

  Range ComputeRangeForAdd3(Word64PairOpOp& add3) {
    DCHECK_EQ(Word64PairOpOp::Kind::kAdd3, add3.kind);
    int num_inputs_with_any_range = 0;
    bool must_register = !HasRegisteredAsUser(&add3);
    for (int i = 0; i < 3; i++) {
      Range range = GetRange(&graph_.Get(add3.input(i)), &add3, must_register);
      if (range != Range::kOne) num_inputs_with_any_range++;
    }
    MarkHasRegisteredAsUser(&add3);
    return num_inputs_with_any_range < 3 ? Range::kOne : Range::kAny;
  }

  Range ComputeRangeForPhi(PhiOp& phi) {
    Range result = Range::kOne;
    bool must_register = !HasRegisteredAsUser(&phi);
    for (OpIndex idx : phi.inputs()) {
      if (GetRange(&graph_.Get(idx), &phi, must_register) != Range::kOne) {
        result = Range::kAny;
      }
    }
    MarkHasRegisteredAsUser(&phi);
    return result;
  }

  void Process(Operation* op) {
    Range old_range = GetStoredRange(op);
    // We'll only call {Process()} on operations we've seen before.
    DCHECK_NE(Range::kUnset, old_range);
    Range new_range = Range::kUnset;
    switch (op->opcode) {
      case Opcode::kWord64PairOp:
        new_range = ComputeRangeForAdd3(op->Cast<Word64PairOpOp>());
        break;
      case Opcode::kPhi:
        new_range = ComputeRangeForPhi(op->Cast<PhiOp>());
        break;
      default:
        // No other ops ever get added to the revisitation queue.
        UNREACHABLE();
    }
    if (new_range != old_range) {
      State& state = states_[op];
      state.range = new_range;
      for (uint32_t i = 0; i < state.num_uses; i++) {
        MarkForRevisit(state.uses[i]);
      }
    }
  }

  // Private fields.

  Graph& graph_;
  Zone* phase_zone_;
  ZoneAbslFlatHashMap<Operation*, State> states_{phase_zone_};
  ZoneVector<Operation*> revisit_queue_{phase_zone_};
  bool bailout_{false};
};

void CarryPropagationPhase::Run(PipelineData* data, Zone* temp_zone) {
  CarryPropagation cp(data->graph(), temp_zone);
  cp.Run();
}

}  // namespace v8::internal::compiler::turboshaft
