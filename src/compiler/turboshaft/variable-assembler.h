// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_

#include "src/base/logging.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

template <class Base>
class VariableAssembler
    : public AssemblerInterface<VariableAssembler<Base>, Base> {
 public:
  VariableAssembler(Graph& input_graph, Graph& output_graph, Zone* phase_zone)
      : AssemblerInterface<VariableAssembler<Base>, Base>(
            input_graph, output_graph, phase_zone),
        block_mappings_map_(input_graph.block_count(), nullptr, phase_zone),
        old_to_new_mapping_(phase_zone),
        seen_(phase_zone),
        queue_(phase_zone),
        vars_(phase_zone) {}

  bool Bind(Block* new_block) {
    if (!Base::Bind(new_block)) return false;
    if (!new_block->IsMerge()) return true;

    // Merge variables if needed
    Block* stop_block = new_block->GetDominator();

    // Resetting {seen_} and {queue_}.
    seen_.clear();
    queue_.clear();
    vars_.clear();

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

    while (!queue_.empty()) {
      Block* block = queue_.back();
      queue_.pop_back();

      if (block->index().id() < block_mappings_map_.size() &&
          block_mappings_map_[block->index().id()] != nullptr) {
        // {block} defined some variables that might need to be merged.
        for (std::pair<OpIndex, OpIndex> mapping :
             *(block_mappings_map_[block->index().id()])) {
          if (vars_.find(mapping.first) == vars_.end()) {
            vars_[mapping.first] = new ZoneVector<OpIndex>(this->phase_zone());
          }
          vars_[mapping.first]->push_back(mapping.second);
        }
      }

      // TODO(dm): on merge blocks, go to dominators rather than stopping.
      if (!block->IsLoopOrMerge()) {
        DCHECK_EQ(block->PredecessorCount(), 1);
        Block* pred = block->LastPredecessor();
        if (pred != stop_block && seen_.find(pred->index()) == seen_.end()) {
          queue_.push_back(pred);
        }
      }
    }

    for (auto& mapping : vars_) {
      if (mapping.second->size() > 1) {
        DCHECK_EQ(mapping.second->size(), new_block->PredecessorCount());
        // We need to merge this variable.
        RegisterRepresentation rep = GetRegisterRepresentation(
            this->output_graph().Get((*mapping.second)[0]));
        OpIndex phi = Base::Phi(base::VectorOf(*mapping.second), rep);
        // old_to_new_mapping_[mapping.first] = phi;
        PrepareMappingForBlock(new_block);
        block_mappings_map_[this->current_block()->index().id()]->push_back(
            std::pair{mapping.first, phi});
      }
    }

    return true;
  }

  OpIndex MapToNewGraph(OpIndex old_index) {
    // auto new_index = old_to_new_mapping_.find(old_index);
    // if (new_index == old_to_new_mapping_.end()) {
    //   return OpIndex::Invalid();
    // }
    for (Block* block = this->current_block(); block != nullptr;
         block = block->GetDominator()) {
      ZoneVector<std::pair<OpIndex, OpIndex>>* block_map =
          block_mappings_map_[block->index().id()];
      if (block_map == nullptr) continue;
      for (auto binding : *block_map) {
        if (binding.first == old_index) {
          std::cout << "VariableAssembler::MapToNewGraph(" << old_index
                    << ") = " << binding.second << "\n";
          return binding.second;
        }
      }
    }
    std::cout << "VariableAssembler::MapToNewGraph(" << old_index
              << ") = NOT FOUND\n";
    return OpIndex::Invalid();
  }

  bool CreateOldToNewMapping(OpIndex old_index, OpIndex new_index,
                             const Block* new_block) {
    // old_to_new_mapping_[old_index] = new_index;
    PrepareMappingForBlock(new_block);
    block_mappings_map_[new_block->index().id()]->push_back(
        std::pair{old_index, new_index});
    return true;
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
          new ZoneVector<std::pair<OpIndex, OpIndex>>(this->phase_zone());
    }
  }

  void PrepareMappingForCurrentBlock() {
    PrepareMappingForBlock(this->current_block());
  }

  // Map from blocks (their ids are used to index in the outmost vector) to the
  // mappings that they define (the .first in the std::pair is the old OpIndex,
  // and the .second is the new OpIndex defined in this block).
  // TODO(dm): should the inner ZoneVector be a HashTable?
  ZoneVector<ZoneVector<std::pair<OpIndex, OpIndex>>*> block_mappings_map_;

  ZoneUnorderedMap<OpIndex, OpIndex> old_to_new_mapping_;

  // {seen_}, {queue_} and {vars_} are used when generating Phis. To save
  // memory, they are declared as instance variables, so that we allocate memory
  // for them only once per VariableAssembler rather than once per Block.
  ZoneUnorderedSet<BlockIndex> seen_;
  ZoneVector<Block*> queue_;
  // TODO(dm): do not use a ZoneVector inside.
  ZoneUnorderedMap<OpIndex, ZoneVector<OpIndex>*> vars_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
