// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/graph.h"

#include <algorithm>
#include <iomanip>

#include "src/base/logging.h"

namespace v8::internal::compiler::turboshaft {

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

std::ostream& operator<<(std::ostream& os, PrintAsBlockHeader block_header) {
  const Block& block = block_header.block;
  os << "\n" << block.kind() << " " << block.index();
  if (block.IsDeferred()) os << " (deferred)";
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
    os << PrintAsBlockHeader{block} << "\n";
    for (const Operation& op : graph.operations(block)) {
      os << std::setw(5) << graph.Index(op).id() << ": " << op << "\n";
    }
  }
  return os;
}

std::ostream& operator<<(std::ostream& os, const Block::Kind& kind) {
  switch (kind) {
    case Block::Kind::kLoopHeader:
      os << "LOOP";
      break;
    case Block::Kind::kMerge:
      os << "MERGE";
      break;
    case Block::Kind::kBranchTarget:
      os << "BLOCK";
      break;
  }
  return os;
}

int Block::GetSuccessors(const Graph& graph, Block** successors,
                         size_t max_successors_count) {
  const Operation& last_op = LastOperation(graph);
  switch (last_op.opcode) {
    case Opcode::kGoto: {
      if (max_successors_count == 0) return -1;
      const GotoOp& goto_op = last_op.Cast<GotoOp>();
      successors[0] = goto_op.destination;
      return 1;
    }
    case Opcode::kBranch: {
      if (max_successors_count < 2) return -1;
      const BranchOp& branch_op = last_op.Cast<BranchOp>();
      successors[0] = branch_op.if_true;
      successors[1] = branch_op.if_false;
      return 2;
    }
    case Opcode::kCallAndCatchException: {
      if (max_successors_count < 2) return -1;
      const CallAndCatchExceptionOp& call_op =
          last_op.Cast<CallAndCatchExceptionOp>();
      successors[0] = call_op.if_success;
      successors[1] = call_op.if_exception;
      return 2;
    }
    case Opcode::kSwitch: {
      const SwitchOp& switch_op = last_op.Cast<SwitchOp>();
      size_t successors_count = switch_op.cases.size() + 1;
      if (max_successors_count < successors_count) return -1;
      for (size_t idx = 0; idx < successors_count - 1; idx++) {
        successors[idx] = switch_op.cases[idx].destination;
      }
      successors[successors_count - 1] = switch_op.default_case;
      return static_cast<int>(successors_count);
    }
    case Opcode::kDeoptimize:
    case Opcode::kUnreachable:
    case Opcode::kReturn:
    case Opcode::kTailCall:
      return 0;
    default:
      UNREACHABLE();
  }
}

}  // namespace v8::internal::compiler::turboshaft
