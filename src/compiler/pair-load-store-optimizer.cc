// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/pair-load-store-optimizer.h"

#include "src/base/logging.h"
#include "src/codegen/tick-counter.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/js-graph.h"
#include "src/compiler/linkage.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/node.h"
#include "src/roots/roots-inl.h"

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

PairLoadStoreOptimizer::PairLoadStoreOptimizer(
    JSHeapBroker* broker, JSGraph* jsgraph, Zone* zone,
    MemoryLowering::AllocationFolding allocation_folding,
    const char* function_debug_name, TickCounter* tick_counter)
    : graph_assembler_(broker, jsgraph, zone, BranchSemantics::kMachine),
      jsgraph_(jsgraph),
      zone_(zone) {}

void PairLoadStoreOptimizer::Optimize() {
  Node* cur = graph()->start();

  ZoneVector<bool> visited(graph()->NodeCount(), false, zone());
  ZoneQueue<Node*> todo(zone());

  auto pop = [&cur, &todo]() {
    cur = nullptr;
    if (!todo.empty()) {
      cur = todo.front();
      todo.pop();
    }
  };

  auto ShouldVisit = [&visited](Node* next, bool update) {
    if (next->opcode() == IrOpcode::kEffectPhi) {
      auto& v = visited[next->id()];
      if (v) return false;
      if (update) v = true;
    }
    return true;
  };

  while (cur) {
    Node* next = nullptr;

    if (!ShouldVisit(cur, true)) {
      pop();
      continue;
    }

    bool uniqueNext = true;
    for (const Edge edge : cur->use_edges()) {
      if (NodeProperties::IsEffectEdge(edge)) {
        Node* n = edge.from();
        if (!ShouldVisit(n, false)) continue;
        if (next) {
          // Multiple next effects found, schedule sub-graph for later visit.
          todo.push(n);
          uniqueNext = false;
        } else {
          next = n;
        }
      }
    }

    if (next == nullptr) {
      pop();
      continue;
    }

    if (uniqueNext && cur->opcode() == IrOpcode::kStore &&
        next->opcode() == IrOpcode::kStore) {
      int diff = CanBePaired(cur, next, jsgraph()->isolate());
      if (diff != 0) {
        CHECK(cur->InputAt(3));
        graph_assembler_.InitializeEffectControl(cur->InputAt(3),
                                                 cur->InputAt(4));
        Node* replacement;
        if (diff > 0) {
          replacement = graph_assembler_.StorePair(
              CombineStoreRepresentation(cur, next), cur->InputAt(0),
              cur->InputAt(1), cur->InputAt(2), next->InputAt(2));
        } else {
          replacement = graph_assembler_.StorePair(
              CombineStoreRepresentation(cur, next), next->InputAt(0),
              next->InputAt(1), next->InputAt(2), cur->InputAt(2));
        }
        CHECK(replacement->InputAt(4));
        NodeProperties::ReplaceUses(next, replacement,
                                    graph_assembler_.effect(),
                                    graph_assembler_.control());
        next->NullAllInputs();
        next->Kill();
        cur->NullAllInputs();
        cur->Kill();
        next = replacement;
      }
    }

    CHECK(cur != next);
    cur = next;
  }
}

Graph* PairLoadStoreOptimizer::graph() const { return jsgraph()->graph(); }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
