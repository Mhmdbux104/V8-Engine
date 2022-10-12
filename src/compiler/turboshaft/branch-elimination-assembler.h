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
  // destination block ends with a branch with a known condition that isn't
  // known anymore upon reaching the destination block (which implies that the
  // destination block is a merge). If that's the case, then we copy the
  // destination block and end it with a Goto to the correct target rather than
  // a Branch.
  // In more details, once we've decided that we want to move up a block:
  //   - Tell the OptimizationPhase that we won't generate this block later, so
  //     that it stores OpIndex::kInvalid for all the MapToNewGraph of this
  //     block.
  //   - Generate the new block now:
  //     * Process each Operation of the block
  //     * Remove the Merge and Phis
  //     * Don't update the MapToNewGraph
  //       -> When the MapToNewGraph of an OpIndex is kInvalid, ask the
  //       assembler to provide the mapping
  //   - Determine when to insert the new Phis.
  //     * Presumably, in EnterBlock we might be able to figure this out.
  //   - small issue with the OptimizationPhase's visitation order: I think that
  //     it's possible for the merge of an if-else to be visited before then
  //     then/else branches.
  //     --> Use an analysis to detect this optimization ahead of time, and use
  //     this analysis to tell the OptimizationPhase to not visit the block /
  //     change the visit order?
  //       --> Just not visit the block is weird, because we need to visit its
  //       dominees, which won't go well if the block hasn't been visited...

 public:
  BranchEliminationAssembler(Graph& input_graph, Graph& output_graph,
                             Zone* phase_zone)
      : AssemblerInterface<BranchEliminationAssembler, Base>(
            input_graph, output_graph, phase_zone),
        dominator_path_(phase_zone),
        known_conditions_(phase_zone, input_graph.DominatorTreeDepth() * 2) {
    PrintF("DominatoTreeDepth: input=%d -- output=%d\n",
           input_graph.DominatorTreeDepth(), output_graph.DominatorTreeDepth());
  }

  struct Entry {
    bool value;
    std::ostream& Print(std::ostream& os) { return os << value; }
  };

  bool Bind(Block* new_block) {
    if (!Base::Bind(new_block)) return false;

    std::cout << "\n\nBind: " << new_block->index() << "\n";
    std::cout << "  known_conditions_ size = " << known_conditions_.Size()
              << "\n";

    known_conditions_.Print();

    std::cout << "Currently in table: ";
    for (Block* b : dominator_path_) {
      std::cout << b->index() << " ";
    }
    std::cout << "\n";

    ResetToBlock(new_block);

    std::cout << "In table after reset: ";
    for (Block* b : dominator_path_) {
      std::cout << b->index() << " ";
    }
    std::cout << "\n";

    ReplayMissingPredecessors(new_block);

    std::cout << "Map cleaning and replay: \n";
    known_conditions_.Print();

    StartLayer(new_block);

    if (new_block->IsBranchTarget()) {
      // TODO(dm): does this really only work for BranchTarget? For Merge
      // blocks, if all the predecessors have the same condition, then it could
      // work as well...
      // The current block is a branch target, so we add the branch condition
      // along with its value in {known_conditions_}.
      DCHECK_EQ(new_block->PredecessorCount(), 1);
      const Operation& op =
          new_block->LastPredecessor()->LastOperation(this->output_graph());
      if (const BranchOp* branch = op.TryCast<BranchOp>()) {
        DCHECK(branch->if_true->index() == new_block->index() ||
               branch->if_false->index() == new_block->index());
        std::cout << "Trying to insert " << branch->condition() << "\n";
        std::cout << "Op: " << this->output_graph().Get(branch->condition())
                  << "\n";
        std::cout << "Iftrue  = " << branch->if_true->index() << "\n";
        std::cout << "Iffalse = " << branch->if_false->index() << "\n";
        std::cout << "current = " << new_block->index() << "\n";
        bool condition_value =
            branch->if_true->index().valid()
                ? branch->if_true->index() == new_block->index()
                : branch->if_false->index() != new_block->index();
        std::cout << "condition_value = " << condition_value << "\n";
        known_conditions_.Insert(branch->condition(), {condition_value});
      }
    }

    return true;
  }

  OpIndex Branch(OpIndex cond, Block* if_true, Block* if_false) {
    std::cout << "BranchEliminationAssembler Optimizing branch: "
              << this->input_graph().Get(this->current_operation_origin())
              << "\n";
    if (next_branch_value_.has_value()) {
      std::cout << "2nd opt -- branch value = " << next_branch_value_.value()
                << "\n";
      // We are actually performing the 2nd optimization, and this branch ends a
      // block that was pulled up.
      PrintF("Setting finalize_terminator_ to true\n");
      this->finalize_terminator_ = true;
      OpIndex return_idx =
          Base::Goto(next_branch_value_.value() ? if_true : if_false);
      next_branch_value_ = base::nullopt;
      return return_idx;
    }
    if (auto cond_value = known_conditions_.Get(cond)) {
      std::cout << "\n @@@@@@@@@ \nWe already know the value. Goto\n\n";
      // We actually already know the value of {cond}. We thus remove the branch
      // (this is the "first" optimization in the documentation at the top of
      // this module)
      return Base::Goto(cond_value->value ? if_true : if_false);
    }
    std::cout << "Nothing fancy to do\n";
    // We can't optimize this branch.
    return Base::Branch(cond, if_true, if_false);
  }

  OpIndex Goto(Block* new_dst) {
    std::cout << "BranchEliminationAssembler Optimizing Goto: "
              << this->input_graph().Get(this->current_operation_origin())
              << "\n";

    Block* old_dst = this->input_graph()
                         .Get(this->current_operation_origin())
                         .template Cast<GotoOp>()
                         .destination;

    if (!old_dst->IsMerge()) return Base::Goto(new_dst);
    if (!old_dst->HasExactlyNPredecessors(2)) return Base::Goto(new_dst);

    std::cout << "Could do something\n";
    if (const BranchOp* branch = old_dst->LastOperation(this->input_graph())
                                     .template TryCast<BranchOp>()) {
      std::cout << "Ends with a branch: " << *branch << "\n";
      OpIndex condition = TryMapToNewGraph(branch->condition());
      if (!condition.valid()) {
        // TryMapToNewGraph failed, which means that {condition} hasn't been
        // seen before.
        std::cout << "But condition hasn't bee seen before\n";
        return Base::Goto(new_dst);
      }
      base::Optional<Entry> condition_value = known_conditions_.Get(condition);
      if (!condition_value.has_value()) {
        std::cout << "But with unknown value...\n";
        return Base::Goto(new_dst);
      }

      std::cout << "Towards the end now\n";
      // Computing which input of Phi to use when visiting {old_dst}.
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
      // still properly be done.
      this->current_block()->SetOrigin(old_dst);
      this->optimization_phase_state()->SetNeedsVariables(old_dst);
      this->optimization_phase_state()->QueueBlockForVisit(
          old_dst, predecessor_count - next_block_phi_input_to_use_index - 1);
      this->finalize_terminator_ = false;
      next_branch_value_ = condition_value->value;
      return OpIndex::Invalid();
    } else {
      std::cout << "Well, cond will still be known later...\n";
      // Destination of Goto is not a branch. Nothing to optimize.
      return Base::Goto(new_dst);
    }
  }

  OpIndex DeoptimizeIf(OpIndex condition, OpIndex frame_state, bool negated,
                       const DeoptimizeParameters* parameters) {
    base::Optional<Entry> condition_value = known_conditions_.Get(condition);
    if (condition_value.has_value()) {
      if ((condition_value->value && !negated) ||
          (!condition_value->value && negated)) {
        // The condition is true, so we always deoptimize.
        return Base::Deoptimize(frame_state, parameters);
      } else {
        // The condition is false, so we never deoptimize.
        return OpIndex::Invalid();
      }
    } else {
      return Base::DeoptimizeIf(condition, frame_state, negated, parameters);
    }
  }

  OpIndex TrapIf(OpIndex condition, bool negated, const TrapId trap_id) {
    base::Optional<Entry> condition_value = known_conditions_.Get(condition);
    if (condition_value.has_value()) {
      if ((condition_value->value && !negated) ||
          (!condition_value->value && negated)) {
        // The condition is true, so we always trap.
        return Base::Unreachable();
      } else {
        // The condition is false, so we never trap.
        return OpIndex::Invalid();
      }
    } else {
      return Base::TrapIf(condition, negated, trap_id);
    }
  }

 private:
  OpIndex TryMapToNewGraph(OpIndex old_index) {
    OpIndex new_index =
        this->optimization_phase_state()->TryMapToNewGraph(old_index);
    if (!new_index.valid()) {
      // Defering to the VariableAssembler.
      AutoVariable* var =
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

  void ClearCurrentEntries() {
    known_conditions_.DropLastLayer();
    dominator_path_.pop_back();
  }

  void StartLayer(Block* block) {
    known_conditions_.StartLayer();
    dominator_path_.push_back(block);
  }

  // Adds to {known_conditions_} and {dominator_path_} the conditions/blocks
  // that related to the dominators of {block} that are not already present.
  void ReplayMissingPredecessors(Block* new_block) {
    base::SmallVector<Block*, 32> missing_blocks;
    for (Block* dom = new_block->GetDominator();
         dom != nullptr && dom != dominator_path_.back();
         dom = dom->GetDominator()) {
      missing_blocks.push_back(dom);
    }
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
          known_conditions_.Insert(branch->condition(), {condition_value});
        }
      }
    }
  }

  ZoneVector<Block*> dominator_path_;
  LayeredHashMap<OpIndex, Entry> known_conditions_;
  base::Optional<bool> next_branch_value_ = base::nullopt;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_
