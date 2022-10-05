// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_

#include "src/base/logging.h"
#include "src/codegen/machine-type.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

struct AutoVariable {
  BlockIndex last_defining_block;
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
        // TODO(dm): is this constructor correct?
        block_mappings_map_(input_graph.block_count(), nullptr, phase_zone),
        seen_(phase_zone),
        queue_(phase_zone),
        vars_(phase_zone) {}

  bool Bind(Block* new_block) {
    if (!Base::Bind(new_block)) return false;
    if (!new_block->IsMerge()) return true;

    // Merge variables if needed
    Block* stop_block = new_block->GetDominator();

    // Resetting {seen_} and {queue_}.
    // seen_.clear();
    // queue_.clear();
    vars_.clear();

    int block_count = 0;
    for (Block* pred = new_block->LastPredecessor(); pred != nullptr;
         pred = pred->NeighboringPredecessor()) {
      VisitPredecessor(pred, stop_block, new_block, block_count);
      block_count += 1;
    }

    // Initializing {queue_} with the immediate predecessors. Note that we'll do
    // depth-first search of the predecessors, which ensures that variables in
    // {vars_} are in the correct order for Phis. Given that we start by adding
    // the last immediate predecessor and finish with the 1st one, the depth
    // first search will start from the 1st predecessor and will finish by the
    // last one.
    for (Block* b = new_block->LastPredecessor(); b != nullptr;
         b = b->NeighboringPredecessor()) {
      if (b != stop_block) {
        queue_.push_back(b);
        seen_.insert(b->index());
      }
    }

    for (auto& mapping : vars_) {
      DCHECK_EQ(mapping.second->size(), new_block->PredecessorCount());
      OpIndex phi = MergeOpIndices(*mapping.second, mapping.first->rep);
      if (phi.valid()) {
        PrepareMappingForBlock(new_block);
        (*block_mappings_map_[this->current_block()->index().id()])
            [mapping.first] = phi;
      }
    }

    return true;
  }

  OpIndex Get(AutoVariable* var, Block* block) {
    PrintF("VariableAssembler::Get(%p) -- Block = B%d\n", var,
           block->index().id());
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

  void Set(AutoVariable* var, OpIndex new_index) {
    var->last_defining_block = this->current_block()->index();
    AddDefinedVariableInCurrentBlock(var, new_index);
  }

  AutoVariable* GetFreshVariable(base::Optional<RegisterRepresentation> rep) {
    return this->phase_zone()->template New<AutoVariable>(BlockIndex::Invalid(),
                                                          rep);
  }

 private:
  void PrepareMappingForBlock(const Block* block) {
    if (block->index().id() >= block_mappings_map_.size()) {
      // We shouldn't create too many new blocks, so a x1.5 growth factor should
      // be already plenty.
      block_mappings_map_.resize(block_mappings_map_.size() * 1.5);
    }
    if (block_mappings_map_[block->index().id()] == nullptr) {
      block_mappings_map_[block->index().id()] =
          new ZoneUnorderedMap<AutoVariable*, OpIndex>(this->phase_zone());
    }
  }

  void PrepareMappingForCurrentBlock() {
    PrepareMappingForBlock(this->current_block());
  }

  void AddDefinedVariableInCurrentBlock(AutoVariable* var, OpIndex index) {
    PrepareMappingForCurrentBlock();
    DCHECK(
        block_mappings_map_[this->current_block()->index().id()]->find(var) ==
        block_mappings_map_[this->current_block()->index().id()]->end());
    (*block_mappings_map_[this->current_block()->index().id()])[var] = index;
  }

  void VisitPredecessor(Block* current_block, Block* dominator,
                        Block* merge_block, bool block_index) {
    seen_.clear();
    queue_.clear();

    queue_.push_back(current_block);

    while (!queue_.empty()) {
      Block* block = queue_.back();
      queue_.pop_back();
      if (block == dominator) continue;
      if (block->index().id() >= block_mappings_map_.size()) continue;
      if (block_mappings_map_[block->index().id()] == nullptr) continue;

      for (auto& binding : *block_mappings_map_[block->index().id()]) {
        if (block_index == 0) {
          DCHECK_EQ(vars_.find(binding.first), vars_.end());
          vars_[binding.first] = new ZoneVector<OpIndex>(this->phase_zone());
        } else if (vars_.find(binding.first) == vars_.end()) {
          // Not found in any of the previous predecessors. In that case, we
          // need to check if it's found from the dominator; because we could be
          // in this situation:
          //
          //     x = 42;
          //     if (c) { x = 24; }
          //     // here we should merge {x}.
          //
          if (OpIndex default_index = Get(binding.first, dominator);
              default_index.valid()) {
            // We need to add as {default_index} as many time as we've seen
            // blocks already.
            vars_[binding.first] = new ZoneVector<OpIndex>(this->phase_zone());
            for (int i = 0; i < block_index; i++) {
              vars_[binding.first]->push_back(binding.second);
            }
          } else {
            // This variable doesn't exist in some/all other predecessors, so we
            // don't merge it.
            continue;
          }
        }
        vars_[binding.first]->push_back(binding.second);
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
          // TODO(dm): we could consider caching the dominator's default
          // OpIndex.
          it->second->push_back(default_index);
          it++;
        } else {
          // Not found in dominator, which means that this AutoVariable should
          // not be merge. Removing from {vars_}.
          it = vars_.erase(it);
        }
      }
    }
  }

  OpIndex MergeOpIndices(ZoneVector<OpIndex> inputs,
                         base::Optional<RegisterRepresentation> maybe_rep) {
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
          UNIMPLEMENTED();

        case Opcode::kFloat64InsertWord32:
        case Opcode::kStore:
        case Opcode::kProtectedStore:
        case Opcode::kIndexedStore:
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

  // Map from blocks (their ids are used to index in the outmost vector) to the
  // mappings that they define (the .first in the std::pair is the old OpIndex,
  // and the .second is the new OpIndex defined in this block).
  // TODO(dm): should the inner ZoneVector be a HashTable?
  ZoneVector<ZoneUnorderedMap<AutoVariable*, OpIndex>*> block_mappings_map_;

  // {seen_}, {queue_} and {vars_} are used when generating Phis. To save
  // memory, they are declared as instance variables, so that we allocate memory
  // for them only once per VariableAssembler rather than once per Block.
  ZoneUnorderedSet<BlockIndex> seen_;
  ZoneVector<Block*> queue_;
  // TODO(dm): do not use a ZoneVector inside.
  ZoneUnorderedMap<AutoVariable*, ZoneVector<OpIndex>*> vars_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
