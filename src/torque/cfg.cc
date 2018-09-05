// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/cfg.h"

#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

void ControlFlowGraph::DeleteUnreachableBlocks() {
  std::vector<bool> visited(next_block_id_);
  std::vector<Block*> worklist;
  worklist.push_back(start_);
  while (!worklist.empty()) {
    Block* block = worklist.back();
    worklist.pop_back();
    if (visited[block->id()]) continue;
    visited[block->id()] = true;
    CHECK(block->IsComplete());
    block->instructions().back()->AppendSuccessorBlocks(&worklist);
  }
  for (auto it = blocks_.begin(); it != blocks_.end();) {
    if (!visited[it->id()]) {
      it = blocks_.erase(it);
    } else {
      ++it;
    }
  }
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
