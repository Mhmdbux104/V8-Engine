// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/zone/zone.h"

namespace v8::internal::compiler::turboshaft {

template <class Next>
class StructuralOptimizationReducer : public Next {
  // This reducer turns if-else cascades that check for if given value
  // is equal to any from a set of constants into a switch with cases
  // constructing from the constants in the set. The last `else` block
  // then becomes the default case.
  // It's implemented by reducing Branches and following an if-else
  // cascade in a single pass, then transforming it in place.
  // TODO(mslekova): Add sample code and graph pictures.

 public:
  using Next::Asm;
  template <class... Args>
  explicit StructuralOptimizationReducer(const std::tuple<Args...>& args)
      : Next(args) {}

  OpIndex ReduceBranch(OpIndex cond, Block* if_true, Block* if_false,
                       BranchHint hint) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceBranch(cond, if_true, if_false, hint);
    }
    if (ShouldSkipOptimizationStep()) goto no_change;

    base::SmallVector<SwitchOp::Case, 16> cases;
    const BranchOp* branch = nullptr;
    ZoneVector<const Block*> false_blocks(Asm().phase_zone());

    OpIndex switch_var = OpIndex::Invalid();
    do {
      CHECK(if_true && if_false);
      const Block* old_if_true = if_true->Origin();
      const Block* old_if_false = if_false->Origin();

      // We've exhausted the cascade, proceed with emitting the Switch.
      if (!old_if_true || !old_if_false) {
        break;
      }

      // The relevant branch blocks from the old graph are inaccessible.
      if (!old_if_true->IsBound() || !old_if_false->IsBound()) {
        break;
      }

      // As long as the else blocks contain only pure ops, we can keep
      // traversing the if-else cascade.
      if (!ContainsOnlyPureOps(old_if_false, Asm().input_graph())) {
        break;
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
      cases.emplace_back(value, if_true, hint);

      // If we encounter a if_false block that doesn't end with a Branch,
      // this means we've reached the end of the cascade.
      const Operation& maybe_branch =
          old_if_false->LastOperation(Asm().input_graph());
      if (maybe_branch.opcode != Opcode::kBranch) {
        break;
      }

      // All pure ops from the if_false block should be executed before
      // the switch, except the last Branch operation (which we drop).
      false_blocks.push_back(old_if_false);

      // Iterate to the next if_false block in the cascade.
      OpIndex new_branch = Asm().template MapToNewGraph<true>(
          Asm().input_graph().Index(maybe_branch));
      if (!new_branch.valid()) break;

      branch =
          &(Asm().output_graph().Get(new_branch).template Cast<BranchOp>());

      CHECK(branch);
      if_true = branch->if_true;
      if_false = branch->if_false;
    } while (true);

    // We haven't gathered any cases for the Switch, just keep the Branch.
    if (!branch) goto no_change;

    // Probably better to keep short if-else cascades as they are.
    if (cases.size() <= 2) goto no_change;

    for (auto false_block : false_blocks) {
      InlineAllWithoutLastOperations(false_block);
    }

    // The last if_true block that ends the cascade becomes the default case.
    Block* default_branch = if_true;
    hint = branch ? branch->hint : BranchHint::kNone;
    Asm().Switch(
        cond,
        Asm().output_graph().graph_zone()->CloneVector(base::VectorOf(cases)),
        Asm().MapToNewGraph(default_branch->index()), hint);
    return OpIndex::Invalid();
  }

 private:
  static bool ContainsOnlyPureOps(const Block* block, const Graph& graph) {
    for (const auto& op : graph.operations(*block).without_last()) {
      OpProperties props = op.Properties();
      // It's fine to allow allocations and reads. Writes and
      // aborting should be disallowed though.
      if (props.observable_when_unused) {
        return false;
      }
    }
    return true;
  }

  // Visits and emits {input_block} right now (ie, in the current block)
  // until the one before the last operation is reached.
  void InlineAllWithoutLastOperations(const Block* input_block) {
    auto all_ops_without_last =
        Asm().input_graph().OperationIndices(*input_block).without_last();

    for (OpIndex op : all_ops_without_last) {
      Asm().InlineOp(op, input_block);
    }
  }
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_
