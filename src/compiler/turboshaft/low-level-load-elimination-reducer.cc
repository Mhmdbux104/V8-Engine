// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/low-level-load-elimination-reducer.h"

namespace v8::internal::compiler::turboshaft {

void LowLevelLoadEliminationAnalyzer::ProcessBlock(const Block& block) {
  //std::cout << "ProcessBlock " << block.index() << "\n";
  BeginBlock(&block);
  if (block.IsLoop()) {
    loop_has_invalidation_.push_back(false);
  }

  for (OpIndex op_idx : graph_.OperationIndices(block)) {
    Operation& op = graph_.Get(op_idx);
    if (ShouldSkipOptimizationStep()) continue;
    if (ShouldSkipOperation(op)) continue;
    switch (op.opcode) {
      case Opcode::kLoad:
        // Eliminate + update state
        ProcessLoad(op_idx, op);
        break;
      case Opcode::kStore:
        // Update state (+ could invalidate aliases)
        ProcessStore(op_idx, op);
        break;
      case Opcode::kAllocate:
        // Create new non-alias
        ProcessAllocate(op_idx, op);
        break;
      case Opcode::kCall:
      case Opcode::kCallAndCatchException:
        // Invalidate aliases and state
        ProcessCall(op_idx, op);
        break;
      case Opcode::kPhi:
        // Update aliases
        ProcessPhi(op_idx, op);
        break;
      case Opcode::kLoadException:
      case Opcode::kRetain:
        // We explicitely break for those operations that have can_write effects
        // but don't actually write.
        break;
      default:
        // TODO: remove this check before landing. It should fail during
        // developement, and I plan on using this to figure out which opcodes
        // I'm missing.
        if (op.Effects().can_write()) {
          std::cout << "Unexpected can_write: " << op << "\n";
        }
        CHECK(!op.Effects().can_write());
        break;
    }
  }
}

void LowLevelLoadEliminationAnalyzer::SetLoopAsInvalidating() {
  for (size_t i = 0; i < loop_has_invalidation_.size(); i++) {
    loop_has_invalidation_[i] = true;
  }
}

void LowLevelLoadEliminationAnalyzer::ProcessLoad(OpIndex op_idx,
                                                   const Operation& op) {
  const LoadOp& load = op.Cast<LoadOp>();
  // const Operation& base = graph_.Get(load.base());

  // if (const ConstantOp* base_cst = base.TryCast<ConstantOp>()) {
  //   if (base_cst->kind == ConstantOp::Kind::kExternal &&
  //       base_cst->storage.external ==
  //           ExternalReference::address_of_jslimit(isolate())) {
  //     // We don't optimize access to address_of_jslimit.
  //     return;
  //   }
  // }

  // TODO: we should probably take define-use distance into account, in order to
  // avoid increasing the register pressure for things that aren't alive for a
  // long time. Or maybe it's not necessary because the register allocator
  // should be good enough to spill those rather than some others?

  // TODO: we should not do this optimization in deferred blocks. Unless, once
  // again, the register allocator is good enough to spill things used in
  // deferred blocks.

  if (OpIndex existing = memory_content_.Find(load); existing.valid()) {
    //std::cout << "Replacing Load " << op_idx << " with previous value "
    //          << existing << "\n";
    replacements_[op_idx] = existing;
    return;
  }
  // Reset the replacement of {op_idx} to Invalid, in case a previous visit of a
  // loop has set it to something else.
  //std::cout << "Keeping Load " << op_idx << "\n";
  replacements_[op_idx] = OpIndex::Invalid();

  memory_content_.Insert(load, op_idx);
}


void LowLevelLoadEliminationAnalyzer::ProcessStore(OpIndex op_idx,
                                                  const Operation& op) {
  const StoreOp& store = op.Cast<StoreOp>();
  OpIndex value = store.value();
  //std::cout << "ProcessStore: " << op << "\n";

  // Updating the known stored values
  if (memory_content_.Invalidate(store)) {
    SetLoopAsInvalidating();
  }
  memory_content_.Insert(store);

  // Updating aliases if the value stored was known as non-aliasing.
  if (non_aliasing_objects_.HasKeyFor(value)) {
    //std::cout << "In Store " << op_idx << " making value " << value
    //            << " maybe-alias\n";
    non_aliasing_objects_.Set(value, false);
  }
}

// Calls to create aliases. Since we only loosely keep track of what can or
// can't alias, we assume that anything that was guaranteed to not alias with
// anything (because it's in {non_aliasing_objects_}) can alias with something
// when coming back from the call.
void LowLevelLoadEliminationAnalyzer::ProcessCall(OpIndex op_idx,
                                                  const Operation& op) {
  DCHECK(op.Is<CallOp>() || op.Is<CallAndCatchExceptionOp>());
  //std::cout << "ProcessCall: " << op << "\n";
  for (OpIndex input : op.inputs()) {
    if (non_aliasing_objects_.HasKeyFor(input) &&
        non_aliasing_objects_.Get(input) == true) {
      // std::cout << "In call " << op_idx << " making input " << input
      //           << " maybe-alias\n";
      SetLoopAsInvalidating();
      non_aliasing_objects_.Set(input, false);
    }
  }
  if (memory_content_.InvalidateMaybeAliasing()) {
    SetLoopAsInvalidating();
  }
}

void LowLevelLoadEliminationAnalyzer::ProcessAllocate(OpIndex op_idx,
                                                      const Operation& op) {
  DCHECK(op.Is<AllocateOp>());
  non_aliasing_objects_.Set(op_idx, true);
  // std::cout << "In block " << current_block_->index() << " setting " <<
  // op_idx
  //           << " to true\n";
  // TODO(dmercadier): the following invalidation is because GC could move
  // things / change things. But I think that it's too agressive and that we
  // could maybe remove it.
  memory_content_.InvalidateMaybeAliasing();
}

void LowLevelLoadEliminationAnalyzer::ProcessPhi(OpIndex op_idx,
                                                 const Operation& op) {
  DCHECK(op.Is<PhiOp>());
  for (OpIndex input : op.inputs()) {
    if (non_aliasing_objects_.HasKeyFor(input)) {
      non_aliasing_objects_.Set(input, false);
    }
  }
}

void LowLevelLoadEliminationAnalyzer::BeginBlock(const Block* block) {
  // Seal the current block first.
  if (current_block_ != nullptr) {
    Seal();
  }

  BeginSnapshot(block);
}

void LowLevelLoadEliminationAnalyzer::BeginSnapshot(const Block* block) {
  // Collect the snapshots of all predecessors.
  {
    predecessor_alias_snapshots_.clear();
    predecessor_memory_snapshots_.clear();
    for (const Block* p = block->LastPredecessor(); p != nullptr;
         p = p->NeighboringPredecessor()) {
      auto pred_snapshots = block_to_snapshot_mapping_[p->index()];
      // When we visit the loop for the first time, the loop header hasn't
      // been visited yet, so we ignore it.
      DCHECK_IMPLIES(!pred_snapshots.has_value(),
                     block->IsLoop() && block->LastPredecessor() == p);
      if (!pred_snapshots.has_value()) {
        //std::cout << "Backedge has no Snapshot, skipping\n";
        continue;
      }
      predecessor_alias_snapshots_.push_back(pred_snapshots->first);
      predecessor_memory_snapshots_.push_back(pred_snapshots->second);
    }
  }

  // Start a new snapshot for this block by merging information from
  // predecessors.
  auto merge_aliases = [&](AliasKey key,
                             base::Vector<const bool> predecessors) -> bool {
    for (bool val : predecessors) {
      if (val == false) return false;
    }
    return true;
  };

  non_aliasing_objects_.StartNewSnapshot(
      base::VectorOf(predecessor_alias_snapshots_), merge_aliases);

  // Merging for {memory_content_} means setting values to Invalid unless both
  // sides have the same value.
  // TODO(dmercadier): we could insert of Phis during the pass to merge existing
  // information. This is a bit hard, because we are currently in an analyzer
  // rather than a reducer. Still, we could "prepare" the insertion now and then
  // really insert them during the Reduce phase of the OptimizationPhase.
  auto merge_memory = [&](MemoryKey key,
                          base::Vector<const OpIndex> predecessors) -> OpIndex {
    for (OpIndex idx : predecessors) {
      if (idx != predecessors[0]) return OpIndex::Invalid();
    }
    return predecessors[0];
  };
  memory_content_.StartNewSnapshot(
      base::VectorOf(predecessor_memory_snapshots_), merge_memory);

  //std::cout << "Start state for this block: ";
  //memory_content_.Print();

  current_block_ = block;
}

void LowLevelLoadEliminationAnalyzer::Seal() {
  DCHECK_NOT_NULL(current_block_);
  block_to_snapshot_mapping_[current_block_->index()] =
      std::pair{non_aliasing_objects_.Seal(), memory_content_.Seal()};
}

}  // namespace v8::internal::compiler::turboshaft
