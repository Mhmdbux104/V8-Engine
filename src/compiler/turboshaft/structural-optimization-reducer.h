// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"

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
    analyzer_.Run();
    Next::Analyze();
  }

  OpIndex ReduceBranch(OpIndex cond, Block* if_true, Block* if_false,
                       BranchHint hint) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceBranch(cond, if_true, if_false, hint);
    }
    if (ShouldSkipOptimizationStep()) goto no_change;

    const BranchCascades& data = analyzer_.GetData();
    OpIndex current_op = Asm().current_operation_origin();
    const auto& subtree = data.find(current_op);
    if (subtree == data.end()) goto no_change;

    base::Vector<SwitchOp::Case> cases =
        base::Vector<SwitchOp::Case>::New(subtree->second.size() - 1);
    size_t index = 0;
    Block* default_case = nullptr;
    for (const auto& block : subtree->second) {
      if (index >= subtree->second.size() - 1) {
        default_case = block;
        break;
      }
      int32_t value = 42;  // TODO(mslekova): Get the value from the analyzer.
      cases[index++] = SwitchOp::Case{value, block, BranchHint::kNone};
    }
    Block* switch_block = Asm().output_graph().NewBlock();
    // TODO(mslekova): Does the next op automatically end up in the new block?
    OpIndex switch_index = Asm().template Emit<SwitchOp>(
        cond, cases, default_case, BranchHint::kNone);
    Asm().output_graph().Finalize(switch_block);
    return switch_index;
  }

 private:
  BranchCascadesAnalyzer analyzer_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_STRUCTURAL_OPTIMIZATION_REDUCER_H_
