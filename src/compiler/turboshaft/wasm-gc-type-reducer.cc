// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/wasm-gc-type-reducer.h"

namespace v8::internal::compiler::turboshaft {

void WasmGCTypeAnalyzer::Run() {
  for (uint32_t block_index = 0; block_index < graph_.block_count();
       block_index++) {
    const Block& block = graph_.Get(BlockIndex{block_index});
    ProcessBlock(block);
  }
}

void WasmGCTypeAnalyzer::ProcessBlock(const Block& block) {
  // Start new snapshot based on predecessor information.
  if (block.HasPredecessors() == 0) {
    // The first block just starts with an empty snapshot.
    DCHECK_EQ(block.index().id(), 0);
    types_table_.StartNewSnapshot();
  } else if (block.IsLoop()) {
    // TODO(mliedtke): Once we want to propagate type information on LoopPhis,
    // we will need to revisit loops to also evaluate the backedge.
    Snapshot forward_edge_snap =
        block_to_snapshot_
            [block.LastPredecessor()->NeighboringPredecessor()->index().id()]
                .value();
    types_table_.StartNewSnapshot(forward_edge_snap);
  } else if (block.IsBranchTarget()) {
    DCHECK_EQ(block.PredecessorCount(), 1);
    types_table_.StartNewSnapshot(
        block_to_snapshot_[block.Predecessors()[0]->index().id()].value());
    const BranchOp* branch =
        block.Predecessors()[0]->LastOperation(graph_).TryCast<BranchOp>();
    if (branch != nullptr) {
      ProcessBranchOnTarget(*branch, block);
    }
  } else {
    DCHECK_EQ(block.kind(), Block::Kind::kMerge);
    CreateMergeSnapshot(block);
  }

  for (OpIndex op_idx : graph_.OperationIndices(block)) {
    Operation& op = graph_.Get(op_idx);
    // TODO(mliedtke): We need a typeguard mechanism. Otherwise, how are we
    // going to figure out the type of an ArrayNew that already got lowered to
    // some __ Allocate?
    switch (op.opcode) {
      case Opcode::kWasmTypeCast:
        ProcessTypeCast(op.Cast<WasmTypeCastOp>());
        break;
      case Opcode::kBranch:
        // Handling branch conditions implying special values is handled on the
        // beginning of the successor block.
      default:
        // TODO(mliedtke): We should try to make sure that we handle all
        // relevant operations above.
        break;
    }
  }
  // Finish snapshot.
  block_to_snapshot_[block.index().id()] = MaybeSnapshot(types_table_.Seal());
}

void WasmGCTypeAnalyzer::ProcessTypeCast(const WasmTypeCastOp& type_cast) {
  OpIndex object = type_cast.object();
  wasm::ValueType input_type = types_table_.Get(object);
  input_type_map_[graph_.Index(type_cast)] = input_type;
  wasm::ValueType target_type = type_cast.config.to;
  wasm::ValueType new_type =
      input_type.is_bottom()
          ? target_type
          : wasm::Intersection(input_type, target_type, module_, module_).type;
  types_table_.Set(type_cast.object(), new_type);
}

void WasmGCTypeAnalyzer::ProcessBranchOnTarget(const BranchOp& branch,
                                               const Block& target) {
  const Operation& condition = graph_.Get(branch.condition());
  switch (condition.opcode) {
    case Opcode::kWasmTypeCheck: {
      if (branch.if_true == &target) {
        // It is known from now on that the type is at least the checked one.
        // TODO(mliedtke): We should use the intersection in case the type check
        // is more generic than the inferred type (see ProcessTypeCast).
        const WasmTypeCheckOp& check = condition.Cast<WasmTypeCheckOp>();
        types_table_.Set(check.object(), check.config.to);
      }
    } break;
    default:
      break;
  }
}

void WasmGCTypeAnalyzer::CreateMergeSnapshot(const Block& block) {
  DCHECK(!block_to_snapshot_[block.index().id()].has_value());
  base::SmallVector<Block*, 8> predecessors = block.Predecessors();
  base::SmallVector<Snapshot, 8> snapshots(predecessors.size());
  std::transform(
      predecessors.begin(), predecessors.end(), snapshots.begin(),
      [this](Block* b) { return block_to_snapshot_[b->index().id()].value(); });
  types_table_.StartNewSnapshot(
      base::VectorOf(snapshots),
      [this](TypeSnapshotTable::Key,
             base::Vector<const wasm::ValueType> predecessors) {
        DCHECK_GT(predecessors.size(), 1);
        wasm::ValueType res = predecessors[0];
        if (res == wasm::ValueType()) return wasm::ValueType();
        for (auto iter = predecessors.begin() + 1; iter != predecessors.end();
             ++iter) {
          if (*iter == wasm::ValueType()) return wasm::ValueType();
          res = wasm::Union(res, *iter, module_, module_).type;
        }
        return res;
      });
}

}  // namespace v8::internal::compiler::turboshaft
