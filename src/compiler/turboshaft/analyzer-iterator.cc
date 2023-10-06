// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/analyzer-iterator.h"

namespace v8::internal::compiler::turboshaft {

void AnalyzerIterator::PopOutdated() {
  while (!stack_.empty()) {
    if (IsOutdated(stack_.back())) {
      stack_.pop_back();
    } else {
      return;
    }
  }
}

Block* AnalyzerIterator::Next() {
  DCHECK(HasNext());
  DCHECK(!IsOutdated(stack_.back()));
  auto [next_block, next_generation] = stack_.back();
  stack_.pop_back();

  Block* next_header = next_block->IsLoop()
                           ? next_block
                           : loop_finder_.GetLoopHeader(next_block);

  // Pushing on the stack the children that are not in the same loop as Next.
  for (Block* child = next_block->LastChild(); child != nullptr;
       child = child->NeighboringChild()) {
    if (loop_finder_.GetLoopHeader(child) != next_header) {
      stack_.push_back({child, next_generation});
    }
  }

  // Pushing on the stack the children that are in the same loop as Next.
  for (Block* child = next_block->LastChild(); child != nullptr;
       child = child->NeighboringChild()) {
    if (loop_finder_.GetLoopHeader(child) == next_header) {
      stack_.push_back({child, next_generation});
    }
  }

  curr_ = {next_block, next_generation};
  visited_[next_block->index()] = next_generation;

  // Note that PopOutdated must be called after updating {visited_}, because
  // this way, if the stack contained initially [{Bx, 1}, {Bx, 2}] (where `Bx`
  // is the same bloc both time and it hasn't been visited before), then we
  // popped the second entry at the begining of this function, but if we call
  // PopOutdate before updating {visited_}, then it won't pop the first entry.
  PopOutdated();

  return next_block;
}

void AnalyzerIterator::MarkLoopForRevisit() {
  DCHECK_NOT_NULL(curr_.block);
  DCHECK(curr_.block->IsBackedge(graph_));
  Block* header = curr_.block->LastOperation(graph_).Cast<GotoOp>().destination;
  stack_.push_back({header, curr_.generation + 1});
}

}  // namespace v8::internal::compiler::turboshaft
