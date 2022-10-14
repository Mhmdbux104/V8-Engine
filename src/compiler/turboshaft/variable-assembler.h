// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_

#include <algorithm>

#include "src/base/logging.h"
#include "src/codegen/machine-type.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

// When cloning a Block or duplicating an Operation, we end up with some
// Operations of the old graph mapping to multiple Operations in the new graph.
// When using those Operations in subsequent Operations, we need to know which
// of the new-Operation to use, and, in particular, if a Block has 2
// predecessors that have a mapping for the same old-Operation, we need to
// merge them in a Phi node. All of this is handled by the VariableAssembler.
//
// The typical workflow when working with the VariableAssembler would be:
//    - At some point, you need to introduce a AutoVariable (for instance
//      because you cloned a block or an Operation) and call GetFreshVariable to
//      get a fresh AutoVariable.
//    - You can then Set the new-Operation associated with this AutoVariable in
//      the current Block (or in a specific Block) with the Set method.
//    - If you later need to set an Operation for this AutoVariable in another
//      Block, call Set again.
//    - At any time, you can call Get to get the new-Operation associated to
//      this AutoVariable. Get will return:
//         * if the current block is dominated by a block who did a Set on the
//           AutoVariable, then the Operation that was Set then.
//         * otherwise, the current block must be dominated by a Merge whose
//           predecessors have all Set this AutoVariable. In that case, the
//           VariableAssembler introduced a Phi in this merge, and will return
//           this Phi.
//
// Note that the VariableAssembler does not do "old-Operation => AutoVariable"
// book-keeping: the users of the AutoVariable should do that themselves (which
// is what OptimizationPhase does for instance).

struct AutoVariable {
  // We keep in each variable the BlockIndex of the last block that defined
  // them. This is later used in Get to speedup the search of the value of this
  // AutoVariable in a block: we can ignore all the blocks whose index is
  // greater than {last_defining_block}.
  BlockIndex last_defining_block;
  // Since AutoVariables need to be merged with Phis, and Phi Operations need to
  // know the RegisterRepresentation of the thing they are merging, AutoVariable
  // have a {rep} field with this representation. Still, some AutoVariable
  // cannot be merged directly, and thus have no RegisterRepresentation
  // (FrameStates for instance).
  base::Optional<RegisterRepresentation> rep;

  AutoVariable(BlockIndex block, base::Optional<RegisterRepresentation> rep)
      : last_defining_block(block), rep(rep) {}
};

template <class Base>
class VariableAssembler
    : public AssemblerInterface<VariableAssembler<Base>, Base> {
 public:
  VariableAssembler(Graph& input_graph, Graph& output_graph, Zone* phase_zone)
      : AssemblerInterface<VariableAssembler<Base>, Base>(
            input_graph, output_graph, phase_zone),
        block_mappings_map_(input_graph.block_count(), nullptr, phase_zone),
        seen_(phase_zone),
        queue_(phase_zone),
        vars_(phase_zone),
        indices_to_merge_(phase_zone) {}

  bool Bind(Block* new_block) {
    if (!Base::Bind(new_block)) return false;
    if (!new_block->IsMerge()) return true;
    if (new_block->HasExactlyNPredecessors(1)) return true;

    // {new_block} is a Merge with multiple predecessors. We thus merge the
    // AutoVariables that are defined in all of the predecessors (variables
    // that are defined in only some of the predecessors are not merged).

    // Since this block's dominator should already have merged variables from
    // its predecessors, there is no need to go past it.
    Block* stop_block = new_block->GetDominator();

    // Collecting in {var_} the variables that need to be merged.
    vars_.clear();
    uint32_t block_count = 0;
    for (Block* pred = new_block->LastPredecessor(); pred != nullptr;
         pred = pred->NeighboringPredecessor()) {
      VisitPredecessor(pred, stop_block, new_block, block_count);
      block_count += 1;
    }

    // Creates Phi nodes to merge the variables in {var_}.
    for (auto& mapping : vars_) {
      DCHECK_EQ(mapping.second->size(), new_block->PredecessorCount());
      OpIndex phi = MergeOpIndices(*mapping.second, mapping.first->rep);
      if (phi.valid()) {
        Set(mapping.first, phi, new_block);
      }
    }

    return true;
  }

  using Base::Get;
  OpIndex Get(AutoVariable* var, Block* block) {
    // Iterating the dominators of {block} until a value for {var} is found.
    for (; block != nullptr; block = block->GetDominator()) {
      if (block->index() > var->last_defining_block) continue;
      ZoneUnorderedMap<AutoVariable*, OpIndex>* mappings =
          block_mappings_map_[block->index().id()];
      if (mappings == nullptr) continue;
      if (auto mapping = mappings->find(var); mapping != mappings->end()) {
        return mapping->second;
      }
    }
    return OpIndex::Invalid();
  }

  OpIndex Get(AutoVariable* var) { return Get(var, this->current_block()); }

  void Set(AutoVariable* var, OpIndex new_index, Block* block) {
    var->last_defining_block = block->index();
    AddDefinedVariableInBlock(var, new_index, block);
  }

  void Set(AutoVariable* var, OpIndex new_index) {
    Set(var, new_index, this->current_block());
  }

  AutoVariable* GetFreshVariable(base::Optional<RegisterRepresentation> rep) {
    return this->phase_zone()->template New<AutoVariable>(BlockIndex::Invalid(),
                                                          rep);
  }

 private:
  // PrepareMappingForBlock updates {block_mappings_map_} to make sure that
  // {block} has a non-null entry in this map.
  void PrepareMappingForBlock(const Block* block) {
    if (block->index().id() >= block_mappings_map_.size()) {
      // We shouldn't create too many new blocks, so a x1.5 growth factor should
      // be already plenty.
      constexpr double kGrowthFactor = 1.5;
      block_mappings_map_.resize(block_mappings_map_.size() * kGrowthFactor);
    }
    if (block_mappings_map_[block->index().id()] == nullptr) {
      block_mappings_map_[block->index().id()] =
          new ZoneUnorderedMap<AutoVariable*, OpIndex>(this->phase_zone());
    }
  }

  void AddDefinedVariableInBlock(AutoVariable* var, OpIndex index,
                                 Block* block) {
    PrepareMappingForBlock(block);
    DCHECK(block_mappings_map_[block->index().id()]->find(var) ==
           block_mappings_map_[block->index().id()]->end());
    (*block_mappings_map_[block->index().id()])[var] = index;
  }

  void VisitPredecessor(Block* current_block, Block* dominator,
                        Block* merge_block, uint32_t block_index) {
    seen_.clear();
    queue_.clear();

    queue_.push_back(current_block);

    while (!queue_.empty()) {
      Block* block = queue_.back();
      queue_.pop_back();
      if (block == dominator) continue;

      if (block->index().id() < block_mappings_map_.size() &&
          block_mappings_map_[block->index().id()] != nullptr) {
        for (auto& binding : *block_mappings_map_[block->index().id()]) {
          if (block_index == 0) {
            DCHECK_EQ(vars_.find(binding.first), vars_.end());
            vars_[binding.first] = new ZoneVector<OpIndex>(this->phase_zone());
          } else if (vars_.find(binding.first) == vars_.end()) {
            // Not found in any of the previous predecessors. In that case, we
            // need to check if it's found from the dominator; because we could
            // be in this situation:
            //
            //     x = 42;
            //     if (c) { x = 24; }
            //     // here we should merge {x}.
            //
            if (OpIndex default_index = Get(binding.first, dominator);
                default_index.valid()) {
              // We need to add as {default_index} as many time as we've seen
              // blocks already.
              vars_[binding.first] =
                  new ZoneVector<OpIndex>(this->phase_zone());
              for (uint32_t i = 0; i < block_index; i++) {
                vars_[binding.first]->push_back(binding.second);
              }
            } else {
              // This variable doesn't exist in some/all other predecessors, so
              // we don't merge it.
              continue;
            }
          }
          vars_[binding.first]->push_back(binding.second);
        }
      }

      if (block->IsLoopOrMerge()) {
        queue_.push_back(block->GetDominator());
      } else {
        DCHECK(block->IsBranchTarget());
        DCHECK_EQ(block->PredecessorCount(), 1);
        queue_.push_back(block->LastPredecessor());
      }
    }

    // It's possible that some variables were not defined in the predecessors of
    // {current_block}, but were defined in previous blocks and also in
    // {dominator} or above. For instance:
    //
    //     x = 42;
    //     if (c) { x = 24; }
    //
    // Here, if {current_block} is the "else", then it doesn't define {x}, but a
    // phi should still be inserted, and we should use the {x = 42} Operation
    // for the current block.
    for (auto it = vars_.begin(); it != vars_.end();) {
      if (it->second->size() != block_index + 1) {
        DCHECK_EQ(it->second->size(), block_index);
        if (OpIndex default_index = Get(it->first, dominator);
            default_index.valid()) {
          it->second->push_back(default_index);
          it++;
        } else {
          // Not found in dominator, which means that this AutoVariable should
          // not be merged. Removing from {vars_}.
          it = vars_.erase(it);
        }
      } else {
        it++;
      }
    }
  }

  OpIndex MergeOpIndices(ZoneVector<OpIndex> inputs,
                         base::Optional<RegisterRepresentation> maybe_rep) {
    std::reverse(inputs.begin(), inputs.end());
    if (maybe_rep.has_value()) {
      // Every Operation that has a RegisterRepresentation can be merged with a
      // simple Phi.
      return Base::Phi(base::VectorOf(inputs), maybe_rep.value());
    } else {
      switch (this->output_graph().Get(inputs[0]).opcode) {
        case Opcode::kStackPointerGreaterThan:
          return Base::Phi(base::VectorOf(inputs),
                           RegisterRepresentation::Word32());
        case Opcode::kFrameConstant:
          return Base::Phi(base::VectorOf(inputs),
                           RegisterRepresentation::PointerSized());

        case Opcode::kFrameState:
          // Merging inputs of the n kFrameState one by one.
          return MergeFrameState(inputs);

        case Opcode::kFloat64InsertWord32:
        case Opcode::kStore:
        case Opcode::kRetain:
        case Opcode::kStackSlot:
        case Opcode::kCheckLazyDeopt:
        case Opcode::kDeoptimize:
        case Opcode::kDeoptimizeIf:
        case Opcode::kTrapIf:
        case Opcode::kParameter:
        case Opcode::kOsrValue:
        case Opcode::kCall:
        case Opcode::kTailCall:
        case Opcode::kUnreachable:
        case Opcode::kReturn:
        case Opcode::kGoto:
        case Opcode::kBranch:
        case Opcode::kCatchException:
        case Opcode::kSwitch:
        case Opcode::kTuple:
        case Opcode::kProjection:
        case Opcode::kSelect:
          return OpIndex::Invalid();

        default:
          // In all other cases, {maybe_rep} should have a value and we
          // shouldn't end up here.
          UNREACHABLE();
      }
    }
  }

  OpIndex MergeFrameState(ZoneVector<OpIndex> frame_states_indices) {
    base::SmallVector<std::reference_wrapper<FrameStateOp>, 32> frame_states;
    for (OpIndex idx : frame_states_indices) {
      frame_states.push_back(
          this->output_graph().Get(idx).template Cast<FrameStateOp>());
    }
    const FrameStateOp& first_frame = frame_states[0].get();

#if DEBUG
    // Making sure that all frame states have the same number of inputs, the
    // same "inlined" field, and the same data.
    for (auto frame_state : frame_states) {
      DCHECK_EQ(first_frame.input_count, frame_state.get().input_count);
      DCHECK_EQ(first_frame.inlined, frame_state.get().inlined);
      DCHECK_EQ(first_frame.data, frame_state.get().data);
    }
#endif

    base::SmallVector<OpIndex, 32> new_inputs;

    // Merging the parent frame states.
    if (first_frame.inlined) {
      indices_to_merge_.clear();
      bool all_parent_frame_states_are_the_same = true;
      for (auto frame_state : frame_states) {
        indices_to_merge_.push_back(frame_state.get().parent_frame_state());
        all_parent_frame_states_are_the_same =
            all_parent_frame_states_are_the_same &&
            first_frame.parent_frame_state() ==
                frame_state.get().parent_frame_state();
      }
      if (all_parent_frame_states_are_the_same) {
        new_inputs.push_back(first_frame.parent_frame_state());
      } else {
        OpIndex merged_parent_frame_state = MergeFrameState(indices_to_merge_);
        new_inputs.push_back(merged_parent_frame_state);
      }
    }

    // Merging the state values.
    for (int i = 0; i < first_frame.state_values_count(); i++) {
      indices_to_merge_.clear();
      bool all_inputs_are_the_same = true;
      for (auto frame_state : frame_states) {
        indices_to_merge_.push_back(frame_state.get().state_value(i));
        all_inputs_are_the_same =
            all_inputs_are_the_same &&
            first_frame.input(i) == frame_state.get().state_value(i);
      }
      if (all_inputs_are_the_same) {
        // This input does not need to be merged, since its identical for all of
        // the frame states.
        new_inputs.push_back(first_frame.state_value(i));
      } else {
        RegisterRepresentation rep = MemoryRepresentation::FromMachineType(
                                         first_frame.state_value_type(i))
                                         .ToRegisterRepresentation();
        OpIndex new_input = MergeOpIndices(indices_to_merge_, rep);
        new_inputs.push_back(new_input);
      }
    }

    return Base::FrameState(base::VectorOf(new_inputs), first_frame.inlined,
                            first_frame.data);
  }

  // Map from blocks (their ids are used to index in the outmost vector) to the
  // mappings that they define (the .first in the std::pair is the old OpIndex,
  // and the .second is the new OpIndex defined in this block).
  ZoneVector<ZoneUnorderedMap<AutoVariable*, OpIndex>*> block_mappings_map_;

  // {seen_}, {queue_} and {vars_} are used when generating Phis. To save
  // memory, they are declared as instance variables, so that we allocate memory
  // for them only once per VariableAssembler rather than once per Block.
  ZoneUnorderedSet<BlockIndex> seen_;
  ZoneVector<Block*> queue_;
  // TODO(dmercadier): {vars_} should not contain ZoneVectors, because this
  // wastes Zone memory. The main alternatives I can think of are:
  //   * Use linked lists instead of vectors, because linked list cells memory
  //     is easy to reuse.
  //   * Use a custom memory allocator that enables reusing memory from one call
  //     to Bind to the next.
  ZoneUnorderedMap<AutoVariable*, ZoneVector<OpIndex>*> vars_;
  // Similarly, {indices_to_merge_} is used when merging FrameStates. We declare
  // it as an instance variable that when ".clear" before using it saves memory.
  ZoneVector<OpIndex> indices_to_merge_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
