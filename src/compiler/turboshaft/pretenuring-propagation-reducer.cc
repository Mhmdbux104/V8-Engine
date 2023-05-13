// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/pretenuring-propagation-reducer.h"

namespace v8::internal::compiler::turboshaft {

AllocGroup* PretenuringPropagationAnalyzer::TryGetGroupFor(OpIndex idx) {
  auto it = allocs_to_groups.find(idx);
  if (it != allocs_to_groups.end()) {
    AllocGroup* init_group = &groups[it->second];
    AllocGroup* group = init_group;
    while (group->moved_to != -1) {
      int new_id = group->moved_to;
      group = &groups[new_id];
    }
    // Updating the groups that we've seen to make subsequent searches faster.
    while (init_group != group) {
      int next = init_group->moved_to;
      init_group->moved_to = group->id;
      init_group = &groups[next];
    }
    return group;
  } else {
    return nullptr;
  }
}

void PretenuringPropagationAnalyzer::RecordAllocations(StoreOp* store) {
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

  AllocGroup* base_group = TryGetGroupFor(base_idx);
  AllocGroup* value_group = TryGetGroupFor(value_idx);
  if (base_group) {
    if (value_group) {
      if (base_group == value_group) return;
      // Merging {second_group} into {first_group}
      base_group->type = Oldest(base_group->type, value_group->type);
      value_group->moved_to = base_group->id;
    } else {
      // Inserting {value_idx} into {first_group}.
      allocs_to_groups.insert({value_idx, base_group->id});
      base_group->type = Oldest(base_group->type, value_type);
    }
  } else if (value_group) {
    // Inserting {base_idx} into {value_group}
    allocs_to_groups.insert({base_idx, value_group->id});
    value_group->type = Oldest(value_group->type, base_type);
  } else {
    // Creating a new group with those 2 allocations
    AllocationType type = Oldest(base_type, value_type);
    int index = next_group_index++;
    DCHECK_EQ(index, groups.size() - 1);
    groups.push_back(AllocGroup{index, type, -1});
    allocs_to_groups.insert({base_idx, index});
    allocs_to_groups.insert({value_idx, index});
  }
}

void PretenuringPropagationAnalyzer::PropagateAllocationTypes() {
  for (auto& it : allocs_to_groups) {
    AllocateOp& alloc = graph.Get(it.first).Cast<AllocateOp>();
    AllocGroup* group = TryGetGroupFor(it.first);
    DCHECK_NOT_NULL(group);
    alloc.type = group->type;
  }
}

void PretenuringPropagationAnalyzer::Run() {
  for (auto& op : graph.AllOperations()) {
    if (ShouldSkipOperation(op)) continue;
    if (StoreOp* store = op.TryCast<StoreOp>()) {
      RecordAllocations(store);
    }
  }

  PropagateAllocationTypes();
}

}  // namespace v8::internal::compiler::turboshaft
