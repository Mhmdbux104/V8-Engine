// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/backend/spill-placer.h"

#include "src/compiler/backend/register-allocator.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {

// Helper class to let us use range-based for over every set bit position in a
// value of type uint64_t.
class BitIterator {
 public:
  explicit BitIterator(uint64_t bits) : bits_(bits) {}
  class State {
   public:
    explicit State(uint64_t bits) : current_(0), bits_(bits) {}
    int operator*() {
      DCHECK_NE(bits_, 0);
      return current_ +
             static_cast<int>(base::bits::CountTrailingZeros64(bits_));
    }
    State& operator++() {
      DCHECK_NE(bits_, 0);
      int offset =
          static_cast<int>(base::bits::CountTrailingZeros64(bits_)) + 1;
      // Shifting right by the full value size is undefined behavior.
      bits_ = offset == 64 ? 0 : bits_ >> offset;
      current_ += offset;
      CheckEnd();
      return *this;
    }
    bool operator==(const State& other) {
      return bits_ == other.bits_ && current_ == other.current_;
    }
    bool operator!=(const State& other) { return !(*this == other); }

   private:
    // Make all end states identical.
    void CheckEnd() {
      if (bits_ == 0) current_ = 0;
    }
    int current_;
    uint64_t bits_;
  };
  State begin() { return State{bits_}; }
  State end() { return State{0}; }

 private:
  uint64_t bits_;
};

}  // namespace

SpillPlacer::SpillPlacer(LiveRangeFinder* finder,
                         TopTierRegisterAllocationData* data, Zone* zone)
    : finder_(finder), data_(data), zone_(zone) {}

SpillPlacer::~SpillPlacer() {
  if (assigned_indices_ > 0) {
    CommitSpills();
  }
}

void SpillPlacer::Add(TopLevelLiveRange* range) {
  InstructionOperand spill_operand = range->GetSpillRangeOperand();
  range->FilterSpillMoves(data(), spill_operand);

  InstructionSequence* code = data_->code();
  InstructionBlock* top_start_block =
      code->GetInstructionBlock(range->Start().ToInstructionIndex());
  RpoNumber top_start_block_number = top_start_block->rpo_number();

  // Check for several cases where spilling at the definition is best.
  // - The value is already moved on-stack somehow so the list of insertion
  //   locations for spilling at the definition is empty.
  // - If the value starts out spilled, then there's no sense in doing
  //   anything other than spilling at the definition.
  // - If the value is defined in a deferred block, then the logic to select
  //   the earliest deferred block as the insertion point would cause
  //   incorrect behavior, so the value must be spilled at the definition.
  // - We haven't seen any indication of performance improvements from seeking
  //   optimal spilling positions except on loop-top phi values, so spill
  //   any value that isn't a loop-top phi at the definition to avoid
  //   increasing the code size for no benefit.
  if (range->GetSpillMoveInsertionLocations(data()) == nullptr ||
      range->spilled() || top_start_block->IsDeferred() ||
      (!FLAG_stress_turbo_late_spilling && !range->is_loop_phi())) {
    range->CommitSpillMoves(data(), spill_operand);
    return;
  }

  for (const LiveRange* child = range; child != nullptr;
       child = child->next()) {
    if (child->spilled()) {
      // Add every block that contains part of this live range.
      for (UseInterval* interval = child->first_interval(); interval != nullptr;
           interval = interval->next()) {
        RpoNumber start_block =
            code->GetInstructionBlock(interval->start().ToInstructionIndex())
                ->rpo_number();
        if (start_block == top_start_block_number) {
          // Can't do late spilling if the first spill is within the
          // definition block.
          range->CommitSpillMoves(data(), spill_operand);
          // Verify that we never added data for this range to the table.
          DCHECK(!IsLatestVreg(range->vreg()));
          return;
        }
        LifetimePosition end = interval->end();
        int end_instruction = end.ToInstructionIndex();
        if (data()->IsBlockBoundary(end)) {
          --end_instruction;
        }
        RpoNumber end_block =
            code->GetInstructionBlock(end_instruction)->rpo_number();
        while (start_block <= end_block) {
          SetSpillRequired(code->InstructionBlockAt(start_block), range->vreg(),
                           top_start_block_number);
          start_block = start_block.Next();
        }
      }
    } else {
      for (const UsePosition* pos = child->first_pos(); pos != nullptr;
           pos = pos->next()) {
        if (pos->type() != UsePositionType::kRequiresSlot) continue;
        InstructionBlock* block =
            code->GetInstructionBlock(pos->pos().ToInstructionIndex());
        RpoNumber block_number = block->rpo_number();
        if (block_number == top_start_block_number) {
          // Can't do late spilling if the first spill is within the
          // definition block.
          range->CommitSpillMoves(data(), spill_operand);
          // Verify that we never added data for this range to the table.
          DCHECK(!IsLatestVreg(range->vreg()));
          return;
        }
        SetSpillRequired(block, range->vreg(), top_start_block_number);
      }
    }
  }

  // If we haven't yet marked anything for this range, then it never needs to
  // spill at all.
  if (!IsLatestVreg(range->vreg())) {
    range->SetLateSpillingSelected(true);
    return;
  }

  SetDefinition(top_start_block_number, range->vreg());
}

class SpillPlacer::Entry {
 public:
  explicit Entry(bool visited = false)
#ifdef DEBUG
      : visited_(visited)
#endif
  {
  }

  void SetSpillRequiredSingleValue(int value_index) {
    DCHECK(!visited_);
    DCHECK_LT(value_index, kValueIndicesPerEntry);
    uint64_t bit = uint64_t{1} << value_index;
    first_bit_ |= bit;
    second_bit_ |= bit;
  }

  void SetDefinitionSingleValue(int value_index) {
    DCHECK(!visited_);
    DCHECK_LT(value_index, kValueIndicesPerEntry);
    uint64_t bit = uint64_t{1} << value_index;
    first_bit_ |= bit;
    DCHECK_EQ(second_bit_ & bit, 0);
  }

  uint64_t SpillRequired() const { return first_bit_ & second_bit_; }

  // For all of the bits set in the mask, update the state of this entry.
  void SetSpillRequiredMask(uint64_t mask) {
    DCHECK(visited_);
    first_bit_ |= mask;
    second_bit_ |= mask;
  }

  uint64_t SpillRequiredInNonDeferredSuccessor() const {
    return ~first_bit_ & second_bit_;
  }

  // For all of the bits set in the mask, update the state of this entry.
  void SetSpillRequiredInNonDeferredSuccessor(uint64_t mask) {
    first_bit_ &= ~mask;
    second_bit_ |= mask;
  }

  uint64_t SpillRequiredInDeferredSuccessor() const {
    DCHECK(visited_);
    return first_bit_ & ~second_bit_;
  }

  // For all of the bits set in the mask, update the state of this entry.
  void SetSpillRequiredInDeferredSuccessor(uint64_t mask) {
    DCHECK(visited_);
    first_bit_ |= mask;
    second_bit_ &= ~mask;
  }

  uint64_t ContainsDefinition() const {
    DCHECK(!visited_);
    return first_bit_ & ~second_bit_;
  }

  uint64_t MightContainDefinition() const {
    DCHECK(visited_);
    return ~first_bit_ & ~second_bit_;
  }

  bool HasAnyData() const { return first_bit_ != 0 || second_bit_ != 0; }

  // Transforms the representation of definition blocks during the first
  // traversal, so we can use only two bits per value.
  void UpdateDefinitionRepresentation() {
    uint64_t defs = ContainsDefinition();
    first_bit_ &= ~defs;
    second_bit_ &= ~defs;
#ifdef DEBUG
    visited_ = true;
#endif
  }

  void VisitOutOfBoundsBlock() {
    DCHECK(!HasAnyData());
#ifdef DEBUG
    visited_ = true;
#endif
  }

 private:
  // The following values can be encoded per (value, block) pair:
  // - 0,0: the value doesn't need to be on-stack in this block
  //        -OR-
  //        the value is defined in this block (if visited_ is true and any
  //        successor's value is not also 0,0)
  // - 1,1: the value needs to be on-stack in this block
  // - 0,1: the value doesn't need to be on-stack in this block, but some
  //        non-deferred successor needs it
  // - 1,0: the value doesn't need to be on-stack in this block, but some
  //        deferred successor needs it
  //        -OR-
  //        the value is defined in this block (if visited_ is false)
  uint64_t first_bit_ = 0;
  uint64_t second_bit_ = 0;

#ifdef DEBUG
  // We limit memory to two bits of state per block by repurposing the (1,0)
  // value to represent the definition block until the first pass visits that
  // block, and repurposing (0,0) afterward. This boolean lets us ensure that
  // we aren't misusing those overlapping states.
  bool visited_;
#endif
};

int SpillPlacer::GetIndexForLatestVreg(int vreg) {
  DCHECK_LE(assigned_indices_, kValueIndicesPerEntry);
  // If this vreg isn't yet the last one in the list, then add it.
  if (!IsLatestVreg(vreg)) {
    if (vreg_numbers_ == nullptr) {
      DCHECK_EQ(assigned_indices_, 0);
      DCHECK_EQ(entries_, nullptr);
      // We lazily allocate these arrays because many functions don't have any
      // values that use SpillPlacer.
      entries_ =
          zone_->NewArray<Entry>(data()->code()->instruction_blocks().size());
      for (size_t i = 0; i < data()->code()->instruction_blocks().size(); ++i) {
        new (&entries_[i]) Entry();
      }
      vreg_numbers_ = zone_->NewArray<int>(kValueIndicesPerEntry);
    }

    if (assigned_indices_ == kValueIndicesPerEntry) {
      // The table is full; commit the current set of values and clear it.
      CommitSpills();
      ClearData();
    }

    vreg_numbers_[assigned_indices_] = vreg;
    ++assigned_indices_;
  }
  return assigned_indices_ - 1;
}

void SpillPlacer::CommitSpills() {
  FirstBackwardPass();
  ForwardPass();
  SecondBackwardPass();
}

void SpillPlacer::ClearData() {
  assigned_indices_ = 0;
  for (int i = 0; i < data()->code()->InstructionBlockCount(); ++i) {
    new (&entries_[i]) Entry();
  }
  first_block_ = RpoNumber::Invalid();
  last_block_ = RpoNumber::Invalid();
}

void SpillPlacer::ExpandBoundsToInclude(RpoNumber block) {
  if (!first_block_.IsValid()) {
    DCHECK(!last_block_.IsValid());
    first_block_ = block;
    last_block_ = block;
  } else {
    if (first_block_ > block) {
      first_block_ = block;
    }
    if (last_block_ < block) {
      last_block_ = block;
    }
  }
}

void SpillPlacer::SetSpillRequired(InstructionBlock* block, int vreg,
                                   RpoNumber top_start_block) {
  // Spilling in loops is bad, so if the block is non-deferred and nested
  // within a loop that the definition point is outside of, then mark the loop
  // top instead.
  if (!block->IsDeferred()) {
    while (block->loop_header().IsValid() &&
           block->loop_header() > top_start_block) {
      block = data()->code()->InstructionBlockAt(block->loop_header());
    }
  }

  int value_index = GetIndexForLatestVreg(vreg);
  entries_[block->rpo_number().ToSize()].SetSpillRequiredSingleValue(
      value_index);
  ExpandBoundsToInclude(block->rpo_number());
}

void SpillPlacer::SetDefinition(RpoNumber block, int vreg) {
  int value_index = GetIndexForLatestVreg(vreg);
  entries_[block.ToSize()].SetDefinitionSingleValue(value_index);
  ExpandBoundsToInclude(block);
}

void SpillPlacer::FirstBackwardPass() {
  // Due to post-order traversal, all successors already have their values set
  // appropriately. Ignore loop back-edges; anything that the loop header
  // needs spilled will be spilled either in the loop header itself or
  // sometime before entering the loop.
  InstructionSequence* code = data()->code();

#ifdef DEBUG
  // Mark blocks after last_block_ as visited.
  for (int i = static_cast<int>(code->instruction_blocks().size()) - 1;
       i > last_block_.ToInt(); --i) {
    entries_[i].VisitOutOfBoundsBlock();
  }
#endif

  for (int i = last_block_.ToInt(); i >= first_block_.ToInt(); --i) {
    RpoNumber block_id = RpoNumber::FromInt(i);
    InstructionBlock* block = code->instruction_blocks()[i];

    Entry& entry = entries_[i];

    // State that will be accumulated from successors.
    uint64_t non_deferred_successor_needs_spill = 0;
    uint64_t deferred_successor_needs_spill = 0;

    for (RpoNumber successor_id : block->successors()) {
      // Ignore loop back-edges.
      if (successor_id <= block_id) continue;

      InstructionBlock* successor = code->InstructionBlockAt(successor_id);
      const Entry& successor_entry = entries_[successor_id.ToSize()];
      if (successor->IsDeferred()) {
        deferred_successor_needs_spill |= successor_entry.SpillRequired();
      } else {
        non_deferred_successor_needs_spill |= successor_entry.SpillRequired();
      }
      deferred_successor_needs_spill |=
          successor_entry.SpillRequiredInDeferredSuccessor();
      non_deferred_successor_needs_spill |=
          successor_entry.SpillRequiredInNonDeferredSuccessor();
    }

    // Starting state of the current block.
    uint64_t defs = entry.ContainsDefinition();
    uint64_t needs_spill = entry.SpillRequired();

    // Info about successors doesn't get to override existing info about
    // definitions and spills required by this block itself.
    deferred_successor_needs_spill &= ~(defs | needs_spill);
    non_deferred_successor_needs_spill &= ~(defs | needs_spill);

    // Unset the definition markings, since that same bit pattern will be
    // interpreted differently later on.
    entry.UpdateDefinitionRepresentation();

    entry.SetSpillRequiredInDeferredSuccessor(deferred_successor_needs_spill);
    entry.SetSpillRequiredInNonDeferredSuccessor(
        non_deferred_successor_needs_spill);
  }

#ifdef DEBUG
  // Mark blocks before first_block_ as visited.
  for (int i = first_block_.ToInt() - 1; i >= 0; --i) {
    entries_[i].VisitOutOfBoundsBlock();
  }
#endif
}

void SpillPlacer::ForwardPass() {
  // Due to RPO traversal, all predecessors already have their values set
  // appropriately. Ignore loop back-edges; anything that the loop header
  // needs spilled will be spilled either in the loop header itself or
  // sometime before entering the loop.
  InstructionSequence* code = data()->code();
  for (int i = first_block_.ToInt(); i <= last_block_.ToInt(); ++i) {
    RpoNumber block_id = RpoNumber::FromInt(i);
    InstructionBlock* block = code->instruction_blocks()[i];

    // Deferred blocks don't need to participate in the forward pass, because
    // their spills all get pulled forward to the earliest possible deferred
    // block (where a non-deferred block jumps to a deferred block), and
    // decisions about spill requirements for non-deferred blocks don't take
    // deferred blocks into account.
    if (block->IsDeferred()) continue;

    Entry& entry = entries_[i];

    // State that will be accumulated from predecessors.
    uint64_t non_deferred_predecessor_needs_spill = 0;
    uint64_t all_non_deferred_predecessors_need_spill =
        static_cast<uint64_t>(int64_t{-1});

    for (RpoNumber predecessor_id : block->predecessors()) {
      // Ignore loop back-edges.
      if (predecessor_id >= block_id) continue;

      InstructionBlock* predecessor = code->InstructionBlockAt(predecessor_id);
      if (predecessor->IsDeferred()) continue;
      const Entry& predecessor_entry = entries_[predecessor_id.ToSize()];
      non_deferred_predecessor_needs_spill |= predecessor_entry.SpillRequired();
      all_non_deferred_predecessors_need_spill &=
          predecessor_entry.SpillRequired();
    }

    // Starting state of the current block.
    uint64_t spill_required_in_non_deferred_successor =
        entry.SpillRequiredInNonDeferredSuccessor();
    uint64_t spill_required_in_any_successor =
        spill_required_in_non_deferred_successor |
        entry.SpillRequiredInDeferredSuccessor();

    // If all of the predecessors agree that a spill is required, then a
    // spill is required. Note that we don't set anything for values that
    // currently have no markings in this block, to avoid pushing data too
    // far down the graph and confusing the next backward pass.
    entry.SetSpillRequiredMask(spill_required_in_any_successor &
                               non_deferred_predecessor_needs_spill &
                               all_non_deferred_predecessors_need_spill);

    // If only some of the predecessors require a spill, but some successor
    // of this block also requires a spill, then this merge point requires a
    // spill. This ensures that no control-flow path through non-deferred
    // blocks ever has to spill twice.
    entry.SetSpillRequiredMask(spill_required_in_non_deferred_successor &
                               non_deferred_predecessor_needs_spill);
  }
}

void SpillPlacer::SecondBackwardPass() {
  // Due to post-order traversal, all successors already have their values set
  // appropriately. Ignore loop back-edges; anything that the loop header
  // needs spilled will be spilled either in the loop header itself or
  // sometime before entering the loop.
  InstructionSequence* code = data()->code();
  for (int i = last_block_.ToInt(); i >= first_block_.ToInt(); --i) {
    RpoNumber block_id = RpoNumber::FromInt(i);
    InstructionBlock* block = code->instruction_blocks()[i];

    Entry& entry = entries_[i];

    // State that will be accumulated from successors.
    uint64_t non_deferred_successor_needs_spill = 0;
    uint64_t deferred_successor_needs_spill = 0;
    uint64_t all_non_deferred_successors_need_spill =
        static_cast<uint64_t>(int64_t{-1});

    for (RpoNumber successor_id : block->successors()) {
      // Ignore loop back-edges.
      if (successor_id <= block_id) continue;

      InstructionBlock* successor = code->InstructionBlockAt(successor_id);
      const Entry& successor_entry = entries_[successor_id.ToSize()];
      if (successor->IsDeferred()) {
        deferred_successor_needs_spill |= successor_entry.SpillRequired();
      } else {
        non_deferred_successor_needs_spill |= successor_entry.SpillRequired();
        all_non_deferred_successors_need_spill &=
            successor_entry.SpillRequired();
      }
    }

    // Starting state of the current block.
    uint64_t possible_defs = entry.MightContainDefinition();

    // If all of the successors of a definition need the value to be
    // spilled, then it should obviously be spilled at the definition.
    uint64_t spill_at_def = possible_defs & non_deferred_successor_needs_spill &
                            all_non_deferred_successors_need_spill;
    for (int index_to_spill : BitIterator(spill_at_def)) {
      int vreg_to_spill = vreg_numbers_[index_to_spill];
      TopLevelLiveRange* top = data()->live_ranges()[vreg_to_spill];
      top->CommitSpillMoves(data(), top->GetSpillRangeOperand());
    }

    if (block->IsDeferred()) {
      DCHECK_EQ(spill_at_def, 0);  // No defs in deferred blocks.
      // Any deferred successor needing a spill is sufficient to make the
      // current block need a spill.
      entry.SetSpillRequiredMask(deferred_successor_needs_spill);
    }

    // Propagate data upward if there are non-deferred successors and they
    // all need a spill, regardless of whether the current block is
    // deferred.
    entry.SetSpillRequiredMask(~possible_defs &
                               non_deferred_successor_needs_spill &
                               all_non_deferred_successors_need_spill);

    // Iterate the successors again to find out which ones require spills at
    // their beginnings, and insert those spills.
    for (RpoNumber successor_id : block->successors()) {
      // Ignore loop back-edges.
      if (successor_id <= block_id) continue;

      InstructionBlock* successor = code->InstructionBlockAt(successor_id);
      const Entry& successor_entry = entries_[successor_id.ToSize()];
      for (int index_to_spill :
           BitIterator(successor_entry.SpillRequired() &
                       ~entry.SpillRequired() & ~spill_at_def)) {
        CommitSpill(vreg_numbers_[index_to_spill], block, successor);
      }
    }
  }
}

void SpillPlacer::CommitSpill(int vreg, InstructionBlock* predecessor,
                              InstructionBlock* successor) {
  TopLevelLiveRange* top = data()->live_ranges()[vreg];
  LiveRangeBoundArray* array = finder_->ArrayFor(vreg);
  LifetimePosition pred_end = LifetimePosition::InstructionFromInstructionIndex(
      predecessor->last_instruction_index());
  LiveRangeBound* bound = array->Find(pred_end);
  InstructionOperand pred_op = bound->range_->GetAssignedOperand();
  DCHECK(pred_op.IsAnyRegister());
  DCHECK_EQ(successor->PredecessorCount(), 1);
  data()->AddGapMove(successor->first_instruction_index(),
                     Instruction::GapPosition::START, pred_op,
                     top->GetSpillRangeOperand());
  successor->mark_needs_frame();
  top->SetLateSpillingSelected(true);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
