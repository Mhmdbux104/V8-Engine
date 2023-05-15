// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/pretenuring-propagation-reducer.h"

namespace v8::internal::compiler::turboshaft {

void PretenuringPropagationAnalyzer::ProcessStore(StoreOp* store) {
  OpIndex base_idx = store->base();
  OpIndex value_idx = store->value();
  AllocateOp* base = graph.Get(base_idx).TryCast<AllocateOp>();
  AllocateOp* value = graph.Get(value_idx).TryCast<AllocateOp>();
  if (!base || !value) return;

  AllocationType base_type = base->type;
  AllocationType value_type = value->type;
  if ((base_type != AllocationType::kOld &&
       base_type != AllocationType::kYoung) ||
      (value_type != AllocationType::kOld &&
       value_type != AllocationType::kYoung)) {
    // The value or the base has an AllocationType that we don't want to
    // change/track.
    return;
  }

  Set* base_set = FindOrCreate(base_idx, base->type);
  Set* value_set = FindOrCreate(value_idx, value->type);

  alloc_sets_.Union(base_set, value_set);
}

void PretenuringPropagationAnalyzer::PropagateAllocationTypes() {
  for (auto& it : allocs_to_sets_) {
    Set* set = alloc_sets_.Find(it.second);
    AllocateOp& alloc = graph.Get(it.first).Cast<AllocateOp>();
    alloc.type = set->data;
  }
}

void PretenuringPropagationAnalyzer::Run() {
  for (auto& op : graph.AllOperations()) {
    if (ShouldSkipOperation(op)) continue;
    if (StoreOp* store = op.TryCast<StoreOp>()) {
      ProcessStore(store);
    }
  }

  PropagateAllocationTypes();
}

}  // namespace v8::internal::compiler::turboshaft
