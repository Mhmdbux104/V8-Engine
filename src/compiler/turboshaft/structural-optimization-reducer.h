// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_

#include "src/common/globals.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

namespace {
using BlockSet = ZoneSet<Block*>;
using BranchCascades = ZoneMap<OpIndex, BlockSet>;
}  // namespace

class BranchCascadesAnalyzer {
 public:
  BranchCascadesAnalyzer(const Graph& graph, Zone* zone)
      : graph_(graph),
        phase_zone_(zone),
        branch_cascades_(zone),
        branches_(zone) {}

  void Run();

  const BranchCascades& GetData() const { return branch_cascades_; }

 private:
  void CollectBranches();
  void TraverseBranchCascades();

  const Graph& graph_;
  Zone* phase_zone_;

  BranchCascades branch_cascades_;

  // The graph is initially filtered to only BranchOps and the list
  // is stored in branches_.
  ZoneSet<OpIndex> branches_;
};

template <class Next>
class StructuralOptimizationReducer : public Next {
  // This reducer turns if-else cascades that check for if given value
  // is equal to any from a set of constants into a switch with cases
  // constructing from the constants in the set. The last `else` block
  // then becomes the default case.
  // It uses an Analyze prepass to gather all candidate Branches (and
  // the subgraphs related to them) and transforms the subgraphs that
  // represent if-else cascades into switches over the same constant
  // values.
  // TODO(mslekova): Add sample code and graph pictures.

 public:
  using Next::Asm;
  template <class... Args>
  explicit StructuralOptimizationReducer(const std::tuple<Args...>& args)
      : Next(args), analyzer_(Asm().input_graph(), Asm().phase_zone()) {}

  void Analyze() {
    // analyzer_.Run();
    Next::Analyze();
  }

  OpIndex ReduceBranch(OpIndex cond, Block* if_true, Block* if_false,
                       BranchHint hint) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceBranch(cond, if_true, if_false, hint);
    }
    if (ShouldSkipOptimizationStep()) goto no_change;

    base::SmallVector<SwitchOp::Case, 16> cases;
    const BranchOp* branch = nullptr;

    OpIndex switch_var = OpIndex::Invalid();
    do {
      CHECK(if_true && if_false);
      const Block* old_if_true = if_true->Origin();
      const Block* old_if_false = if_false->Origin();

      // We've exhausted the cascade, proceed with emitting the Switch.
      if (!old_if_true || !old_if_false) {
        break;
      }

      // As long as the else blocks contain only pure ops, we can keep
      // traversing the if-else cascade. Otherwise, we abort from reducing.
      if (!old_if_false->ContainsOnlyPureOps(Asm().input_graph())) {
        goto no_change;
      }

      // If we encounter a condition that is not equality, we can't turn it
      // into a switch case.
      // TODO(mslekova): Should we support reducing partial cascades?
      const Operation& maybe_equal = Asm().output_graph().Get(cond);
      if (maybe_equal.opcode != Opcode::kEqual) {
        goto no_change;
      }
      const EqualOp& equal = maybe_equal.template Cast<EqualOp>();

      // We handle the two symmetric cases for equality:
      //  - var_is_left == true <=> EqualOp(variable, constant)
      //  - var_is_left == false <=> EqualOp(constant, variable)
      const Operation& left_op = Asm().output_graph().Get(equal.left());
      const Operation& right_op = Asm().output_graph().Get(equal.right());
      bool var_is_left;
      if (left_op.Is<ConstantOp>()) {
        var_is_left = false;
      } else if (right_op.Is<ConstantOp>()) {
        var_is_left = true;
      } else {
        goto no_change;
      }

      // We can only turn Word32 constant equals to switch cases.
      const ConstantOp& const_op = var_is_left ? right_op.Cast<ConstantOp>()
                                               : left_op.Cast<ConstantOp>();
      if (const_op.kind != ConstantOp::Kind::kWord32) {
        goto no_change;
      }

      // If we encounter equal to a different value, we can't introduce
      // a switch.
      // TODO(mslekova): Again, possibly handle partial cascades?
      OpIndex current_var = var_is_left ? equal.left() : equal.right();
      if (!switch_var.valid()) {
        switch_var = current_var;
      } else if (switch_var != current_var) {
        goto no_change;
      }

      // The if_true block becomes the corresponding switch case block.
      uint32_t value = const_op.word32();
      BranchHint hint = branch ? branch->hint : BranchHint::kNone;
      cases.emplace_back(value, Asm().MapToNewGraph(old_if_true->index()),
                         hint);

      // If we encounter a if_false block that doesn't end with a Branch,
      // this means we've reached the end of the cascade.
      OpIndex next_branch = old_if_false->end();
      const Operation& maybe_branch = Asm().input_graph().Get(next_branch);
      if (maybe_branch.opcode != Opcode::kBranch) {
        break;
      }

      // All pure ops from the if_false block should be executed before
      // the switch, except the last Branch operation (which we drop).
      Asm().CloneAndInlineBlock(old_if_false);
      Asm().output_graph().RemoveLast();

      // Iterate to the next if_false block in the cascade.
      branch = &(maybe_branch.Cast<BranchOp>());

      CHECK(branch);
      if_true = branch->if_true;
      if_false = branch->if_false;
    } while (true);

    // We haven't gathered any cases for the Switch, just keep the Branch.
    if (!branch) goto no_change;

    // The last if_true block that ends the cascade becomes the default case.
    Block* default_branch = if_true;
    hint = branch ? branch->hint : BranchHint::kNone;
    Asm().Switch(cond, Asm().phase_zone()->CloneVector(base::VectorOf(cases)),
                 Asm().MapToNewGraph(default_branch->index()), hint);
    return OpIndex::Invalid();
  }

 private:
  BranchCascadesAnalyzer analyzer_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_
