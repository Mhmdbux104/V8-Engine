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
#include "src/utils/utils.h"

namespace v8::internal::compiler::turboshaft {

template <class Base>
class BranchEliminationAssembler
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
  //     |         \  /         becomes            |     |
  //     |        merge1        ======>            B3    B3
  //     |          B3                             |     |
  //     -------> branch                           |     |
  //               /  \                            B4    B5
  //              /    \                            \    /
  //             B4    B5                            \  /
  //              \    /                             merge
  //               \  /
  //              merge2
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
  // destination block ends with a branch whose condition is already known. If
  // that's the case, then we copy the destination block and end it with a Goto
  // to the correct target rather than a Branch.

 public:
  BranchEliminationAssembler(Graph& input_graph, Graph& output_graph,
                             Zone* phase_zone)
      : AssemblerInterface<BranchEliminationAssembler, Base>(
            input_graph, output_graph, phase_zone),
        dominator_path_(phase_zone),
        known_conditions_(phase_zone, input_graph.DominatorTreeDepth() * 2) {}

  bool Bind(Block* new_block) {
    if (!Base::Bind(new_block)) return false;

    // Update {known_conditions_} based on where {new_block} is in the dominator
    // tree.
    ResetToBlock(new_block);
    ReplayMissingPredecessors(new_block);
    StartLayer(new_block);

    if (new_block->IsBranchTarget()) {
      // The current block is a branch target, so we add the branch condition
      // along with its value in {known_conditions_}.
      DCHECK_EQ(new_block->PredecessorCount(), 1);
      const Operation& op =
          new_block->LastPredecessor()->LastOperation(this->output_graph());
      if (const BranchOp* branch = op.TryCast<BranchOp>()) {
        DCHECK(branch->if_true->index() == new_block->index() ||
               branch->if_false->index() == new_block->index());
        bool condition_value =
            branch->if_true->index().valid()
                ? branch->if_true->index() == new_block->index()
                : branch->if_false->index() != new_block->index();
        known_conditions_.Insert(branch->condition(), condition_value);
      }
    }

    return true;
  }

  OpIndex ReduceBranch(OpIndex cond, Block* if_true, Block* if_false) {
    std::cout << "Branch: " << cond << " ? " << if_true << " : " << if_false
              << "\n";
    if (next_branch_value_.has_value()) {
      std::cout << "2nd opt\n";
      // We are actually performing the 2nd optimization, and this branch ends a
      // block that was pulled up. We replace it by a Goto.
      OpIndex return_idx =
          Base::ReduceGoto(next_branch_value_.value() ? if_true : if_false);
      next_branch_value_ = base::nullopt;
      return return_idx;
    }
    if (auto cond_value = known_conditions_.Get(cond)) {
      std::cout << "Known condition\n";
      // We already know the value of {cond}. We thus remove the branch (this is
      // the "first" optimization in the documentation at the top of this
      // module).
      return Base::ReduceGoto(*cond_value ? if_true : if_false);
    }
    std::cout << "Nothing to be done\n";
    // We can't optimize this branch.
    return Base::ReduceBranch(cond, if_true, if_false);
  }

  OpIndex ReduceGoto(Block* new_dst) {
    Block* old_dst = this->input_graph()
                         .Get(this->current_operation_origin())
                         .template Cast<GotoOp>()
                         .destination;
    if (!old_dst->IsMerge()) return Base::ReduceGoto(new_dst);
    if (old_dst->HasExactlyNPredecessors(1)) {
      // There is no point in trying the 2nd optimization: this would remove
      // neither Phi nor Branch.
      return Base::ReduceGoto(new_dst);
    }

    if (const BranchOp* branch = old_dst->LastOperation(this->input_graph())
                                     .template TryCast<BranchOp>()) {
      OpIndex condition = TryMapToNewGraph(branch->condition());
      if (!condition.valid()) {
        // The condition of the subsequent block's Branch hasn't been visited
        // before, so we definitely don't know its value.
        return Base::ReduceGoto(new_dst);
      }
      base::Optional<bool> condition_value = known_conditions_.Get(condition);
      if (!condition_value.has_value()) {
        // We've already visited the subsequent block's Branch condition, but we
        // don't know its value right now.
        return Base::ReduceGoto(new_dst);
      }

      // The next block {new_dst} is a Merge, and ends with a Branch whose
      // condition is already known. As per the 2nd optimization, we'll process
      // {new_dst} right away, and we'll end it with a Goto instead of its
      // current Branch.

      // Computing which input of Phi operations to use when visiting {old_dst}.
      // (it's a little bit more complicated than just iterating predecessors
      // and counting where "input_block" is, because predecessors are in
      // reverse order compared to Phi inputs).
      int predecessor_count = 0;
      int next_block_phi_input_to_use_index = 0;
      bool found_current = false;
      for (Block* prev = old_dst->LastPredecessor(); prev != nullptr;
           prev = prev->NeighboringPredecessor()) {
        if (prev == this->input_block()) {
          found_current = true;
        }
        predecessor_count++;
        if (!found_current) next_block_phi_input_to_use_index++;
      }
      // Updating the origin of "current_block", so that translating Phis can
      // still properly be done (in OptimizationPhase::ReducePhi).
      this->current_block()->SetOrigin(old_dst);
      // There is no guarantees that {old_dst} will be entirely removed thanks
      // to this optimization, since it's possible that it has predecessors for
      // which this optimization didn't apply. As a result, we call
      // SetNeedsVariables for {old_dst}, so that if it's ever generated
      // normally, Variables are used when emitting its content, so that
      // they can later be merged when control flow merges with the current
      // version of {old_dst} that we just cloned.
      this->optimization_phase_state()->SetNeedsVariables(old_dst);
      // Tell the OptimizationPhase to visit {old_dst}'s content right now.
      this->optimization_phase_state()->QueueBlockForVisit(
          old_dst, predecessor_count - next_block_phi_input_to_use_index - 1);
      // The next branch that we'll encounter will be {old_dst}'s last
      // instruction. Instead of a branch, we'll generate a Goto to the correct
      // destination depending on {condition_value}/{next_branch_value_}.
      next_branch_value_ = *condition_value;
      return OpIndex::Invalid();
    } else {
      // Destination of Goto does not end with a branch. Nothing to optimize.
      return Base::ReduceGoto(new_dst);
    }
  }

  OpIndex ReduceDeoptimizeIf(OpIndex condition, OpIndex frame_state,
                             bool negated,
                             const DeoptimizeParameters* parameters) {
    base::Optional<bool> condition_value = known_conditions_.Get(condition);
    if (condition_value.has_value()) {
      if ((*condition_value && !negated) || (!*condition_value && negated)) {
        // The condition is true, so we always deoptimize.
        return Base::ReduceDeoptimize(frame_state, parameters);
      } else {
        // The condition is false, so we never deoptimize.
        return OpIndex::Invalid();
      }
    } else {
      return Base::ReduceDeoptimizeIf(condition, frame_state, negated,
                                      parameters);
    }
  }

  OpIndex ReduceTrapIf(OpIndex condition, bool negated, const TrapId trap_id) {
    base::Optional<bool> condition_value = known_conditions_.Get(condition);
    if (condition_value.has_value()) {
      if ((*condition_value && !negated) || (!*condition_value && negated)) {
        // The condition is true, so we always trap.
        return Base::ReduceUnreachable();
      } else {
        // The condition is false, so we never trap.
        return OpIndex::Invalid();
      }
    } else {
      return Base::ReduceTrapIf(condition, negated, trap_id);
    }
  }

 private:
  OpIndex TryMapToNewGraph(OpIndex old_index) {
    OpIndex new_index =
        this->optimization_phase_state()->TryMapToNewGraph(old_index);
    if (!new_index.valid()) {
      // Defering to the VariableAssembler (well, the mapping of old_index to
      // Variables is maintained by OptimizationPhase rather than
      // VariableAssembler).
      Variable* var =
          this->optimization_phase_state()->GetVariableFor(old_index);
      if (var != nullptr) {
        return this->Get(var);
      } else {
        return OpIndex::Invalid();
      }
    }
    return new_index;
  }

  // Resets {known_conditions_} and {dominator_path_} up to the 1st dominator of
  // {block} that they contain.
  void ResetToBlock(Block* block) {
    Block* target = block->GetDominator();
    while (!dominator_path_.empty() && target != nullptr &&
           dominator_path_.back() != target) {
      if (dominator_path_.back()->Depth() > target->Depth()) {
        ClearCurrentEntries();
      } else if (dominator_path_.back()->Depth() < target->Depth()) {
        target = target->GetDominator();
      } else {
        // {target} and {dominator_path.back} have the same depth but are not
        // equal, so we go one level up for both.
        ClearCurrentEntries();
        target = target->GetDominator();
      }
    }
  }

  // Removes the latest entry in {known_conditions_} and {dominator_path_}.
  void ClearCurrentEntries() {
    known_conditions_.DropLastLayer();
    dominator_path_.pop_back();
  }

  void StartLayer(Block* block) {
    known_conditions_.StartLayer();
    dominator_path_.push_back(block);
  }

  // ReplayMissingPredecessors adds to {known_conditions_} and {dominator_path_}
  // the conditions/blocks that related to the dominators of {block} that are
  // not already present. This can happen when control-flow changes during the
  // OptimizationPhase, which results in a block being visited not right after
  // its dominator. For instance, when optimizing a double-diamond like:
  //
  //                  B0
  //                 /  \
  //                /    \
  //               B1    B2
  //                \    /
  //                 \  /
  //                  B3
  //                 /  \
  //                /    \
  //               B4    B5
  //                \    /
  //                 \  /
  //                  B6
  //                 /  \
  //                /    \
  //               B7    B8
  //                \    /
  //                 \  /
  //                  B9
  //
  // In this example, where B0, B3 and B6 branch on the same condition, the
  // blocks are actually visited in the following order: B0 - B1 - B3/1 - B2 -
  // B3/2 - B4 - B5 - ... (note how B3 is duplicated and visited twice because
  // from B1/B2 its branch condition is already known; I've noted the duplicated
  // blocks as B3/1 and B3/2). In the new graph, the dominator of B4 is B3/1 and
  // the dominator of B5 is B3/2. Except that upon visiting B4, the last visited
  // block is not B3/1 but rather B3/2, so, we have to reset {known_conditions_}
  // to B0, and thus miss that we actually know branch condition of B0/B3/B6 and
  // we thus won't optimize the 3rd diamond.
  //
  // To overcome this issue, ReplayMissingPredecessors will add the information
  // of the missing predecessors of the current block to {known_conditions_}. In
  // the example above, this means that when visiting B4,
  // ReplayMissingPredecessors will add the information of B3/1 to
  // {known_conditions_}.
  void ReplayMissingPredecessors(Block* new_block) {
    // Collect blocks that need to be replayed.
    base::SmallVector<Block*, 32> missing_blocks;
    for (Block* dom = new_block->GetDominator();
         dom != nullptr && dom != dominator_path_.back();
         dom = dom->GetDominator()) {
      missing_blocks.push_back(dom);
    }
    // Actually does the replaying, starting from the oldest block and finishing
    // with the newest one (so that they will later be removed in the correct
    // order).
    for (auto it = missing_blocks.rbegin(); it != missing_blocks.rend(); ++it) {
      Block* block = *it;
      StartLayer(block);

      if (block->IsBranchTarget()) {
        const Operation& op =
            block->LastPredecessor()->LastOperation(this->output_graph());
        if (const BranchOp* branch = op.TryCast<BranchOp>()) {
          DCHECK(branch->if_true->index() == block->index() ||
                 branch->if_false->index() == block->index());
          bool condition_value =
              branch->if_true->index().valid()
                  ? branch->if_true->index() == block->index()
                  : branch->if_false->index() != block->index();
          known_conditions_.Insert(branch->condition(), condition_value);
        }
      }
    }
  }

  ZoneVector<Block*> dominator_path_;
  LayeredHashMap<OpIndex, bool> known_conditions_;
  base::Optional<bool> next_branch_value_ = base::nullopt;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_
