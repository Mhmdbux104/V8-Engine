// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/pretenuring-propagation-reducer.h"

namespace v8::internal::compiler::turboshaft {

void PretenuringPropagationAnalyzer::ProcessStore(const StoreOp& store) {
  OpIndex base_idx = store.base();
  OpIndex value_idx = store.value();
  const Operation& base = graph.Get(base_idx);
  const Operation& value = graph.Get(base_idx);

  Set* base_set = TryFind(base, base_idx);
  Set* value_set = TryFind(value, value_idx);
  if (!base_set || !value_set) {
    return;
  }

  alloc_sets_.Union(base_set, value_set);
}

void PretenuringPropagationAnalyzer::ProcessPhi(const PhiOp& phi) {
  int i = 0;
  Set* phi_set = nullptr;
  for (; i < phi.input_count && !phi_set; i++) {
    phi_set = TryFind(phi.input(i));
  }
  if (phi_set == nullptr) {
    // None of the inputs of this Phi are an Allocate operation (or a Phi with
    // Allocate inputs).
    return;
  }

  for (; i < phi.input_count; i++) {
    Set* set = TryFind(phi.input(i));
    if (set) {
      alloc_sets_.Union(phi_set, set);
    }
  }

  allocs_to_sets_.insert({graph.Index(phi), phi_set});
}

void PretenuringPropagationAnalyzer::ProcessAllocate(
    const AllocateOp& allocate) {
  if (allocate.type == AllocationType::kYoung ||
      allocate.type == AllocationType::kOld) {
    Create(graph.Index(allocate), allocate.type);
  }
}

void PretenuringPropagationAnalyzer::PropagateAllocationTypes() {
  for (auto& it : allocs_to_sets_) {
    if (AllocateOp* alloc = graph.Get(it.first).TryCast<AllocateOp>()) {
      Set* set = alloc_sets_.Find(it.second);
      alloc->type = set->data;
    }
  }
}

void PretenuringPropagationAnalyzer::ReprocessLoopPhis(const Block& block) {
  for (auto& op : graph.operations(block)) {
    if (ShouldSkipOperation(op)) continue;
    if (PhiOp* phi = op.TryCast<PhiOp>()) {
      ProcessPhi(*phi);
    } else {
      // Phis are always at the begining of a Block, so if we have a non-phi
      // Operation, then there are no more Phis in this block.
      return;
    }
  }
}

void PretenuringPropagationAnalyzer::ProcessBlock(const Block& block) {
  for (auto& op : graph.operations(block)) {
    if (ShouldSkipOperation(op)) {
      continue;
    }
    switch (op.opcode) {
      case Opcode::kStore:
        ProcessStore(op.Cast<StoreOp>());
        break;
      case Opcode::kAllocate:
        ProcessAllocate(op.Cast<AllocateOp>());
        break;
      case Opcode::kPhi:
        ProcessPhi(op.Cast<PhiOp>());
        break;
      case Opcode::kGoto: {
        const Block* destination = op.Cast<GotoOp>().destination;
        if (destination->index() < block.index()) {
          DCHECK(destination->IsLoop());
          ReprocessLoopPhis(*destination);
        }
        break;
      }
      default:
        break;
    }
  }
}

void PretenuringPropagationAnalyzer::Run() {
  for (auto& block : graph.blocks()) {
    ProcessBlock(block);
  }

  PropagateAllocationTypes();
}

}  // namespace v8::internal::compiler::turboshaft
