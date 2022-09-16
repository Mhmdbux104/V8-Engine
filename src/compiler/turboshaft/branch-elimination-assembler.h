// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_

#include "src/base/bits.h"
#include "src/base/optional.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/layered-hash-map.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

template <class Base>
class BranchEliminationAssembler final
    : public AssemblerInterface<BranchEliminationAssembler<Base>, Base> {
  // # General overview
  //
  // BranchEliminationAssembler optimizes branches in two ways:
  //
  //   1- When a branch is nested in another branch and uses the same condition,
  //     then we can get rid of this branch and keep only the correct target.
  //     For instance:
  //
  //         if (cond) {
  //              if (cond) print("B1");
  //              else print("B2");
  //         } else {
  //              if (cond) print("B3");
  //              else print("B4");
  //         }
  //
  //     Will be simplified to:
  //
  //         if (cond) {
  //              print("B1");
  //         } else {
  //              print("B4");
  //         }
  //
  //     Because the 1st nested "if (cond)" is always true, and the 2nd is
  //     always false.
  //
  //     Or, if you prefer a more graph-oriented visual representation:
  //
  //           condition                             condition
  //           |   |   |                                 |
  //       -----   |   ------                            |
  //       |       |        |                            |
  //       |       v        |                            v
  //       |     branch     |                         branch
  //       |     /     \    |                          /   \
  //       |    /       \   |                         /     \
  //       v   /         \  v         becomes        v       v
  //       branch      branch         ======>       B1       B4
  //        /  \        /  \
  //       /    \      /    \
  //      B1     B2   B3     B4
  //
  //
  //   2- When 2 consecutive branches (where the 2nd one is after the merging of
  //     the 1st one) have the same condition, we can pull up the 2nd branch to
  //     get rid of the merge of the 1st branch and the branch of the 2nd
  //     branch. For instance:
  //
  //         if (cond) {
  //             B1;
  //         } else {
  //             B2;
  //         }
  //         B3;
  //         if (cond) {
  //             B4;
  //         } else {
  //             B5;
  //         }
  //
  //     Will be simplified to:
  //
  //         if (cond) {
  //             B1;
  //             B3;
  //             B4;
  //         } else {
  //             B2;
  //             B3;
  //             B5;
  //         }
  //
  //     Or, if you prefer a more graph-oriented visual representation:
  //
  //           condition                          condition
  //           |     |                                |
  //     -------     |                                |
  //     |           v                                v
  //     |        branch                           branch
  //     |         /  \                              /  \
  //     |        /    \                            /    \
  //     |       B1    B2                          B1    B2
  //     |        \    /                           |     |
  //     |         \  /          becomes           |     |
  //     |        merge          ======>           B3    B3
  //     \          /                              |     |
  //      \        /                               |     |
  //       \      /                                B4    B5
  //          B3                                    \    /
  //          |                                      \  /
  //          |                                      merge
  //        branch
  //         /  \
  //        /    \
  //       B4    B5
  //        \    /
  //         \  /
  //        merge2
  //
  //
  // # Technical overview of the implementation
  //
  // We iterate the graph in dominator order, and maintain a hash map of
  // conditions with a resolved value along the current path. For instance, if
  // we have:
  //     if (c) { B1 } else { B2 }
  // when iterating B1, we'll know that |c| is true, while when iterating
  // over B2, we'll know that |c| is false.
  // When reaching a Branch, we'll insert the condition in the hash map, while
  // when reaching a Merge, we'll remove it.
  //
  // Then, the 1st optimization (nested branches with the same condition) is
  // trivial: we just look in the hashmap if the condition is known, and only
  // generate the right branch target without generating the branch itself.
  //
  // For the 2nd optimization, when generating a Goto, we check if the
  // destination block ends with a branch with a known condition that isn't
  // known anymore upon reaching the destination block (which implies that the
  // destination block is a merge). If that's the case, then we copy the
  // destination block and end it with a Goto to the correct target rather than
  // a Branch.

 public:
  BranchEliminationAssembler(Graph* graph, Zone* phase_zone)
      : AssemblerInterface<BranchEliminationAssembler, Base>(graph, phase_zone),
        graph_(graph),
        current_depth_(0),
        known_conditions_(phase_zone, graph->DominatorTreeDepth() * 2) {}

  void EnterBlock(const Block& block) {
    // Clearing entries of {known_conditions_} that are not valid anymore.
    int new_depth = block.Depth();
    DCHECK_IMPLIES(current_depth_ == 0, new_depth != 0);
    DCHECK_LE(new_depth, current_depth_ + 1);
    while (current_depth_ >= new_depth) {
      known_conditions_.DropLastLayer();
    }
    known_conditions_.StartLayer();
    current_depth_ = new_depth;

    if (block.IsBranchTarget()) {
      // The current block is a branch target, so we add the branch condition
      // along with its value in {known_conditions_}.
      DCHECK_EQ(block.PredecessorCount(), 1);
      const Operation& op = LastBlockOperation(block.LastPredecessor());
      if (const BranchOp* branch = op.TryCast<BranchOp>()) {
        DCHECK(branch->if_true->index() == block.index() ||
               branch->if_false->index() == block.index());
        known_conditions_.Insert(branch->condition(),
                                 branch->if_true->index() == block.index());
      }
    }
  }

  OpIndex Branch(OpIndex cond, Block* if_true, Block* if_false) {
    // The current block ends with a branch, checking if we can remove this
    // branch (if the condition is already known in {known_conditions_}).
    if (auto cond_value = known_conditions_.Get(cond)) {
      return Base::Goto(*cond_value ? if_true : if_false);
    }
    return Base::Branch(cond, if_true, if_false);
  }

 private:
  const Operation& LastBlockOperation(const Block* block) {
    return graph_->Get(graph_->PreviousIndex(block->end()));
  }
  Graph* graph_;
  int current_depth_;
  LayeredHashMap<OpIndex, bool> known_conditions_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_
