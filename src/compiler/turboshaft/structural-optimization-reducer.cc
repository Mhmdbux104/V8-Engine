// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/structural-optimization-reducer.h"

namespace v8::internal::compiler::turboshaft {

void BranchCascadesAnalyzer::Run() {
  printf("Used\n");
  CollectBranches();
  TraverseBranchCascades();
}

void BranchCascadesAnalyzer::CollectBranches() {
  for (auto& op : graph_.AllOperations()) {
    if (ShouldSkipOperation(op)) continue;
    OpIndex op_index = graph_.Index(op);
    if (op.Is<BranchOp>()) {
      branches_.insert(op_index);
    }
  }
  printf("Collected branches: %lu\n", branches_.size());
}

void BranchCascadesAnalyzer::TraverseBranchCascades() {
  for (auto index : branches_) {
    const BranchOp& branch = graph_.Get(index).Cast<BranchOp>();
    // OpIndex branch_index = graph_.Index(branch);
    Block* if_true = branch.if_true;
    Block* if_false = branch.if_false;
    if (if_false->ContainsOnlyPureOps(graph_)) {
      BranchCascades::iterator subtree = branch_cascades_.find(index);
      if (subtree == branch_cascades_.end()) {
        branch_cascades_.insert(make_pair(index, BlockSet(phase_zone_)));
      } else {
        subtree->second.insert(if_true);
      }
    }
  }
}

}  // namespace v8::internal::compiler::turboshaft
