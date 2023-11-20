// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/graph.h"

#include <algorithm>
#include <iomanip>

#include "src/base/logging.h"

namespace v8::internal::compiler::turboshaft {

void Graph::GenerateDominatorTree(bool needs_reset) {
  if (needs_reset) {
    for (Block* block : bound_blocks_) {
      block->ResetDominators();
      DCHECK(block->IsBound());
      DCHECK(block->IsComplete());
    }
  }
  if (SHOULD_PRINT) std::cout << *this << "\n";

  // {is_ready} returns true if {block}'s dominator can be computed, ie, if the
  // dominators of all of its predecessors have been computed. If {block} is a
  // loop header, then return true if the dominator of its forward edge has been
  // computed, but its backedge one hasn't been computed (this ensures that we
  // visit loop headers only once).
  auto is_ready = [](Block* block) {
    if (block->IsLoop()) {
      return block->ForwardEdgePredecessor()->HasDominatorComputed() &&
             !block->BackedgePredecessor()->HasDominatorComputed();
    }
    if (block->PredecessorCount() == 1) {
      // {is_ready} is only called on blocks that have at least one predecessor
      // ready. So, if it has a single predecessor, we don't bother checking if
      // it's ready or not: it should be.
      DCHECK(block->LastPredecessor()->HasDominatorComputed());
      return true;
    }
    for (Block* pred : block->PredecessorsIterable()) {
      if (!pred->HasDominatorComputed()) {
        if (SHOULD_PRINT)
          std::cout << "Block B" << block->index().id()
                    << " not ready because of pred B" << pred->index().id()
                    << "\n";
        return false;
      }
    }
    return true;
  };

  base::SmallVector<Block*, 32> stack;
  stack.push_back(&StartBlock());
  while (!stack.empty()) {
    Block* curr = stack.back();
    if (SHOULD_PRINT)
      std::cout << "Computing dominators for block B" << curr->index().id()
                << "\n";
    stack.pop_back();
    DCHECK(is_ready(curr));
    curr->ComputeDominator(Block::DominatorComputation::kOffline);
    DCHECK(curr->HasDominatorComputed());

    for (Block* next : SuccessorBlocks(*curr, *this)) {
      if (is_ready(next)) {
        stack.push_back(next);
      }
    }
  }
}

// PrintDominatorTree prints the dominator tree in a format that looks like:
//
//    0
//    ╠ 1
//    ╠ 2
//    ╠ 3
//    ║ ╠ 4
//    ║ ║ ╠ 5
//    ║ ║ ╚ 6
//    ║ ╚ 7
//    ║   ╠ 8
//    ║   ╚ 16
//    ╚ 17
//
// Where the numbers are the IDs of the Blocks.
// Doing so is mostly straight forward, with the subtelty that we need to know
// where to put "║" symbols (eg, in from of "╠ 5" above). The logic to do this
// is basically: "if the current node is not the last of its siblings, then,
// when going down to print its content, we add a "║" in front of each of its
// children; otherwise (current node is the last of its siblings), we add a
// blank space " " in front of its children". We maintain this information
// using a stack (implemented with a std::vector).
void Block::PrintDominatorTree(std::vector<const char*> tree_symbols,
                               bool has_next) const {
  // Printing the current node.
  if (tree_symbols.empty()) {
    // This node is the root of the tree.
    PrintF("B%d\n", index().id());
    tree_symbols.push_back("");
  } else {
    // This node is not the root of the tree; we start by printing the
    // connectors of the previous levels.
    for (const char* s : tree_symbols) PrintF("%s", s);
    // Then, we print the node id, preceeded by a ╠ or ╚ connector.
    const char* tree_connector_symbol = has_next ? "╠" : "╚";
    PrintF("%s B%d\n", tree_connector_symbol, index().id());
    // And we add to the stack a connector to continue this path (if needed)
    // while printing the current node's children.
    const char* tree_cont_symbol = has_next ? "║ " : "  ";
    tree_symbols.push_back(tree_cont_symbol);
  }
  // Recursively printing the children of this node.
  base::SmallVector<Block*, 8> children = Children();
  for (Block* child : children) {
    child->PrintDominatorTree(tree_symbols, child != children.back());
  }
  // Removing from the stack the "║" or " " corresponding to this node.
  tree_symbols.pop_back();
}

void Block::RepositionLastPredecessor(int new_index) {
  int pred_count = PredecessorCount();
  DCHECK_LT(new_index, pred_count);
  if (new_index == pred_count - 1) {
    // Since predecessor are in reverse order, if {new_index} indicates the
    // last predecessor, there is nothing to do.
    return;
  }
  Block* new_block = last_predecessor_;

  // Setting the 2nd block as the {last_predecessor_} and removing {new_block}
  // from the predecessors altogether.
  last_predecessor_ = new_block->neighboring_predecessor_;

  // TODO: is this really correct?
  Block* pred = last_predecessor_;
  for (int i = 1; i < pred_count - new_index - 1; i++) {
    pred = pred->neighboring_predecessor_;
  }
  new_block->neighboring_predecessor_ = pred->neighboring_predecessor_;
  pred->neighboring_predecessor_ = new_block;
  DCHECK_NOT_NULL(last_predecessor_);
  DCHECK_EQ(pred_count, PredecessorCount());
}

std::ostream& operator<<(std::ostream& os, PrintAsBlockHeader block_header) {
  const Block& block = block_header.block;
  os << block.kind() << " " << block_header.block_id;
  if (!block.Predecessors().empty()) {
    os << " <- ";
    bool first = true;
    for (const Block* pred : block.Predecessors()) {
      if (!first) os << ", ";
      os << pred->index();
      first = false;
    }
  }
  return os;
}

std::ostream& operator<<(std::ostream& os, const Graph& graph) {
  for (const Block& block : graph.blocks()) {
    os << "\n" << PrintAsBlockHeader{block} << "\n";
    for (const Operation& op : graph.operations(block)) {
      os << std::setw(5) << graph.Index(op).id() << ": " << op << "\n";
    }
  }
  return os;
}

std::ostream& operator<<(std::ostream& os, const Block::Kind& kind) {
  switch (kind) {
    case Block::Kind::kLoopHeader:
      return os << "LOOP";
    case Block::Kind::kMerge:
      return os << "MERGE";
    case Block::Kind::kBranchTarget:
      return os << "BLOCK";
  }
}

#ifdef DEBUG
void Block::CheckAddPredecessorInvariants(const Graph& graph) {
  if (IsBound()) {
    DCHECK(graph.is_being_modified_inplace() ||
           (Predecessors().size() == 1 && kind_ == Kind::kLoopHeader));
  }
}
#endif

}  // namespace v8::internal::compiler::turboshaft
