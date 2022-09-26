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
        old_to_new_mapping_(phase_zone) {}

  bool Bind(Block* new_block) {
    if (!Base::Bind(new_block)) return false;
    if (!new_block->IsMerge()) return true;

    // Merge variables if needed
    Block* stop_block = new_block->GetDominator();

    ZoneUnorderedSet<BlockIndex> seen(this->phase_zone());
    ZoneVector<Block*> queue(this->phase_zone());
    // Initializing {queue} with the immediate predecessors. Note that we'll do
    // depth-first search of the predecessors, which ensures that variables in
    // {vars} are in the correct order for Phis.
    for (Block* b = new_block->LastPredecessor(); b != nullptr;
         b = b->NeighboringPredecessor()) {
      if (b != stop_block) {
        queue.push_back(b);
        seen.insert(b->index());
      }
    }

    ZoneUnorderedMap<OpIndex, ZoneVector<OpIndex>*> vars(this->phase_zone());
    while (!queue.empty()) {
      Block* block = queue.back();
      queue.pop_back();

      if (block_mappings_map_[block->index().id()] != nullptr) {
        // {block} defined some variables that might need to be merged.
        for (std::pair<OpIndex, OpIndex> mapping :
             *(block_mappings_map_[block->index().id()])) {
          if (vars.find(mapping.first) == vars.end()) {
            vars[mapping.first] = new ZoneVector<OpIndex>(this->phase_zone());
          }
          vars[mapping.first]->push_back(mapping.second);
        }
      }

      // TODO(dm): stopping at Loops/Merges is probably not valid.
      if (!block->IsLoopOrMerge()) {
        for (Block* pred = block->LastPredecessor(); pred != nullptr;
             pred = pred->NeighboringPredecessor()) {
          if (pred != stop_block && seen.find(pred->index()) == seen.end()) {
            queue.push_back(pred);
          }
        }
      }
    }

    for (auto& mapping : vars) {
      if (mapping.second->size() > 1) {
        // We need to merge this variable.
        RegisterRepresentation rep = GetRegisterRepresentation(
            this->output_graph().Get((*mapping.second)[0]));
        OpIndex phi = Base::Phi(base::VectorOf(*mapping.second), rep);
        old_to_new_mapping_[mapping.first] = phi;
        PrepareMappingForCurrentBlock();
        block_mappings_map_[this->current_block()->index().id()]->push_back(
            std::pair{mapping.first, phi});
      }
    }

    return true;
  }

  OpIndex MapToNewGraph(OpIndex old_index) {
    auto new_index = old_to_new_mapping_.find(old_index);
    DCHECK_NE(new_index, old_to_new_mapping_.end());
    return new_index->second;
  }

  bool CreateOldToNewMapping(OpIndex old_index, OpIndex new_index) {
    old_to_new_mapping_[old_index] = new_index;
    PrepareMappingForCurrentBlock();
    block_mappings_map_[this->current_block()->index().id()]->push_back(
        std::pair{old_index, new_index});
    return true;
  }

 private:
  void PrepareMappingForCurrentBlock() {
    if (this->current_block()->index().id() >= block_mappings_map_.size()) {
      // We shouldn't create too many new blocks, so a x1.5 growth factor should
      // be already plenty.
      block_mappings_map_.resize(block_mappings_map_.size() * 1.5);
    }
    if (block_mappings_map_[this->current_block()->index().id()] == nullptr) {
      block_mappings_map_[this->current_block()->index().id()] =
          new ZoneVector<std::pair<OpIndex, OpIndex>>(this->phase_zone());
    }
  }

  // Map from blocks (their ids are used to index in the outmost vector) to the
  // mappings that they define (the .first in the std::pair is the old OpIndex,
  // and the .second is the new OpIndex defined in this block).
  ZoneVector<ZoneVector<std::pair<OpIndex, OpIndex>>*> block_mappings_map_;

  ZoneUnorderedMap<OpIndex, OpIndex> old_to_new_mapping_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_VARIABLE_ASSEMBLER_H_
