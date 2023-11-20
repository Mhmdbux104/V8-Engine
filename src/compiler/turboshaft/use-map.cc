// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/use-map.h"

#include "src/compiler/turboshaft/graph.h"

namespace v8::internal::compiler::turboshaft {

UseMap::UseMap(const Graph& graph, Zone* zone)
    : table_(graph.op_id_count(), zone, &graph),
      uses_(zone),
      saturated_uses_(zone) {
  std::vector<std::pair<OpIndex, OpIndex>> delayed_phi_uses;

  // We preallocate for 2 uses per operation.
  uses_.reserve(graph.op_id_count() * 2);

  // We skip {offset:0} to use {offset == 0} as uninitialized.
  uint32_t offset = 1;
  for (uint32_t index = 0; index < graph.block_count(); ++index) {
    BlockIndex block_index(index);
    const Block& block = graph.Get(block_index);

    auto block_ops = graph.OperationIndices(block);
    for (OpIndex op_index : block_ops) {
      const Operation& op = graph.Get(op_index);
      // When we see a definition, we allocate space in the {uses_}.
      DCHECK_EQ(table_[op_index].offset, 0);
      DCHECK_EQ(table_[op_index].count, 0);

      if (op.saturated_use_count.IsSaturated()) {
        table_[op_index].offset =
            -static_cast<int32_t>(saturated_uses_.size()) - 1;
        saturated_uses_.emplace_back(zone);
        saturated_uses_.back().reserve(std::numeric_limits<uint8_t>::max());
      } else {
        table_[op_index].offset = offset;
        offset += op.saturated_use_count.Get();
        uses_.resize(offset);
      }

      if (block.IsLoop()) {
        if (op.Is<PhiOp>()) {
          DCHECK_EQ(op.input_count, 2);
          DCHECK_EQ(PhiOp::kLoopPhiBackEdgeIndex, 1);
          AddUse(&graph, op.input(0), op_index);
          // Delay back edge of loop Phis.
          delayed_phi_uses.emplace_back(op.input(1), op_index);
          continue;
        }
      }

      // Add uses.
      for (OpIndex input_index : op.inputs()) {
        AddUse(&graph, input_index, op_index);
      }
    }
  }

  for (auto [input_index, op_index] : delayed_phi_uses) {
    AddUse(&graph, input_index, op_index);
  }
}

base::Vector<const OpIndex> UseMap::uses(OpIndex index) const {
  DCHECK(index.valid());
  int32_t offset = table_[index].offset;
  uint32_t count = table_[index].count;
  DCHECK_NE(offset, 0);
  if (V8_LIKELY(offset > 0)) {
    return base::Vector<const OpIndex>(uses_.data() + offset, count);
  } else {
    DCHECK_EQ(count, saturated_uses_[-offset - 1].size());
    return base::Vector<const OpIndex>(saturated_uses_[-offset - 1].data(),
                                       count);
  }
}

void UseMap::AddUse(const Graph* graph, OpIndex node, OpIndex use) {
  int32_t input_offset = table_[node].offset;
  uint32_t& input_count = table_[node].count;
  DCHECK_NE(input_offset, 0);
  if (V8_LIKELY(input_offset > 0)) {
    DCHECK_LT(input_count, graph->Get(node).saturated_use_count.Get());
    DCHECK(!uses_[input_offset + input_count].valid());
    uses_[input_offset + input_count] = use;
  } else {
    ZoneVector<OpIndex>& uses = saturated_uses_[-input_offset - 1];
    DCHECK_EQ(uses.size(), input_count);
    uses.emplace_back(use);
  }
  ++input_count;
}

VariableUseMap::VariableUseMap(Graph& graph, Zone* zone)
    : graph_(graph),
      zone_(zone),
      uses_(graph.op_id_count(), nullptr, zone, &graph) {
  for (OpIndex idx : graph.AllOperationIndices()) {
    const Operation& op = graph.Get(idx);
    if (op.Is<TupleOp>()) {
      // Tuple uses should be ignored.
      continue;
    }
    // Updating the uses of {idx}'s inputs.
    for (OpIndex input : op.inputs()) {
      // TODO(dmercadier): an operation could be used multiple times in another
      // one. We should make sure that in such cases, only one use is recorded
      // in {uses_}.
      ZoneVector<OpIndex>* input_use_map = uses_[input];
      if (input_use_map == nullptr) {
        // Allocating the input's uses vector.
        input_use_map = zone->New<ZoneVector<OpIndex>>(zone);
        input_use_map->reserve(graph.Get(input).saturated_use_count.Get());
        uses_[input] = input_use_map;
      }
      input_use_map->push_back(idx);
    }
  }
}

base::Vector<const OpIndex> VariableUseMap::uses(OpIndex index) const {
  ZoneVector<OpIndex>* uses = uses_[index];
  if (uses == nullptr) return {};
  return base::VectorOf(*uses);
}

void VariableUseMap::Remove(OpIndex index) {
  // TODO(dmercadier): this is suboptimal because we're removing items from
  // vectors. Using a better datastructure might be useful (a list won't be
  // ideal because lookup would be slow, but maybe a balanced binary search tree
  // is a good compromise?).
  const Operation& op = graph_.Get(index);
  for (OpIndex input : op.inputs()) {
    ZoneVector<OpIndex>* input_uses = uses_[input];
    base::erase(*input_uses, index);
  }
}

void VariableUseMap::Add(const Operation& op, OpIndex index) {
  DCHECK_EQ(graph_.Index(op), index);
  for (OpIndex input : op.inputs()) {
    if (uses_[input] == nullptr) {
      // When calling `Add`, we could be in-place updating the graph, which
      // could insert new operations in the graph, which wouldn't have an entry
      // in this VariableUseMap. When that happens, we lazily create their
      // inputs.
      uses_[input] = zone_->New<ZoneVector<OpIndex>>(zone_);
    }
    uses_[input]->push_back(index);
  }
}

void VariableUseMap::AddSingleUse(OpIndex input, OpIndex user) {
  if (uses_[input] == nullptr) {
    uses_[input] = zone_->New<ZoneVector<OpIndex>>(zone_);
  }
  uses_[input]->push_back(user);
  if (SHOULD_PRINT) std::cout << "Just added use from " << input << " to " << user << "\n";
 if (SHOULD_PRINT)  std::cout << "uses_[" << input << "] = " << uses_[input] << "\n";
}

void VariableUseMap::ShareUses(OpIndex from, OpIndex to) {
  // TODO: maybe sharing is not such a good idea.
  if (uses_[from] == nullptr) return;
  if (uses_[to] != nullptr) {
    uses_[to]->insert(uses_[to]->end(), uses_[from]->begin(),
                      uses_[from]->end());
  } else {
    uses_[to] = uses_[from];
  }
}

}  // namespace v8::internal::compiler::turboshaft
