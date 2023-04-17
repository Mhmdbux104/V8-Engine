// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/pair-load-store-reducer.h"

#include "src/compiler/machine-graph.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {

StoreRepresentation CombineStoreRepresentation(Node* a, Node* b) {
  auto arep = StoreRepresentationOf(a->op());
  auto brep = StoreRepresentationOf(b->op());
  CHECK(arep.write_barrier_kind() == brep.write_barrier_kind());
  int sz = ElementSizeLog2Of(arep.representation());
  CHECK(sz == ElementSizeLog2Of(brep.representation()));
  MachineRepresentation merged;
  switch (sz) {
    case 2:
      merged = MachineRepresentation::kWord32;
      break;
    case 3:
      merged = MachineRepresentation::kWord64;
      break;
    default:
      UNREACHABLE();
  }
  return StoreRepresentation(merged, arep.write_barrier_kind());
}

int CanBePaired(Node* node1, Node* node2, Isolate* isolate) {
  DCHECK(node1->opcode() == IrOpcode::kStore &&
         node1->opcode() == IrOpcode::kStore);

  Node* base1 = node1->InputAt(0);
  Node* base2 = node2->InputAt(0);
  if (base1 != base2) {
    return 0;
  }

  auto rep1 = StoreRepresentationOf(node1->op());
  auto rep2 = StoreRepresentationOf(node2->op());
  int sz = ElementSizeLog2Of(rep1.representation());
  if (rep1.write_barrier_kind() != WriteBarrierKind::kNoWriteBarrier ||
      rep2.write_barrier_kind() != WriteBarrierKind::kNoWriteBarrier ||
      sz != ElementSizeLog2Of(rep2.representation())) {
    return 0;
  }

  if (rep1.representation() == MachineRepresentation::kFloat32 ||
      rep1.representation() == MachineRepresentation::kFloat64 ||
      rep2.representation() == MachineRepresentation::kFloat32 ||
      rep2.representation() == MachineRepresentation::kFloat64) {
    return 0;
  }
  if (sz < 2 || sz > 3) return 0;

  Node* index1 = node1->InputAt(1);
  Node* index2 = node2->InputAt(1);

  int idx1, idx2;
  if (index1->opcode() == IrOpcode::kInt64Constant) {
    idx1 = static_cast<int>(OpParameter<int64_t>(index1->op()));
  } else if (index1->opcode() == IrOpcode::kInt32Constant) {
    idx1 = static_cast<int>(OpParameter<int32_t>(index1->op()));
  } else {
    return 0;
  }
  if (index2->opcode() == IrOpcode::kInt64Constant) {
    idx2 = static_cast<int>(OpParameter<int64_t>(index2->op()));
  } else if (index2->opcode() == IrOpcode::kInt32Constant) {
    idx2 = static_cast<int>(OpParameter<int32_t>(index2->op()));
  } else {
    return 0;
  }

  int bytesize = 1 << sz;
  int diff = idx2 - idx1;
  if (diff != bytesize && diff != -bytesize) {
    return 0;
  }

  return diff;
}

}  // namespace

PairLoadStoreReducer::PairLoadStoreReducer(Editor* editor,
                                           MachineGraph* mcgraph,
                                           Isolate* isolate)
    : AdvancedReducer(editor), mcgraph_(mcgraph), isolate_(isolate) {}

Reduction PairLoadStoreReducer::Reduce(Node* cur) {
  if (cur->opcode() != IrOpcode::kStore) {
    return Reduction();
  }

  Node* prev = cur->InputAt(3);
  if (prev->opcode() != IrOpcode::kStore) {
    return Reduction();
  }

  if (prev->UseCount() != 1) {
    return Reduction();
  }

  int diff = CanBePaired(prev, cur, isolate_);
  if (diff == 0) {
    return Reduction();
  }

  if (diff > 0) {
    prev->InsertInput(mcgraph_->zone(), 3, cur->InputAt(2));
  } else {
    NodeProperties::ReplaceValueInput(prev, cur->InputAt(1), 1);
    prev->InsertInput(mcgraph_->zone(), 2, cur->InputAt(2));
  }
  NodeProperties::ChangeOp(prev, mcgraph_->machine()->StorePair(
                                     CombineStoreRepresentation(prev, cur)));
  Replace(cur, prev);
  cur->Kill();
  cur->NullAllInputs();
  return Reduction(prev);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
