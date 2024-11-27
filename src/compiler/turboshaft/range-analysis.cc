// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/range-analysis.h"

#include "src/base/bits.h"
#include "src/compiler/turboshaft/graph.h"

namespace v8::internal::compiler::turboshaft {

RangeAnalysisResult RangeAnalysis::Run(const Graph& input_graph, Zone* zone) {
  RangeAnalysis analysis(input_graph, zone);
  analysis.super::Run();
  return RangeAnalysisResult{&input_graph, analysis.table_,
                             std::move(analysis.input_snapshots_),
                             std::move(analysis.opindex_to_key_map_)};
}

RangeAnalysis::RangeAnalysis(const Graph& input_graph, Zone* zone)
    : super(input_graph, zone) {}

void RangeAnalysis::ProcessOperation(OpIndex index, const Operation& op) {
  switch (op.opcode) {
    case Opcode::kConstant: {
      const ConstantOp& constant = op.Cast<ConstantOp>();
      if (constant.kind == ConstantOp::Kind::kWord32) {
        // || constant.kind == ConstantOp::Kind::kWord64) {
        Set(index, Range::Constant(static_cast<uint32_t>(
                       static_cast<int32_t>(constant.integral()))));
      } else {
        Set(index, Range::Any());
      }
      break;
    }
    case Opcode::kWordBinop: {
      const WordBinopOp& binop = op.Cast<WordBinopOp>();
      if (binop.kind == WordBinopOp::Kind::kAdd &&
          binop.rep == WordRepresentation::Word32()) {
        Range lhs = Get(binop.left());
        Range rhs = Get(binop.right());
        Range result = Range::Add(lhs, rhs, zone_);
        Set(index, result);
      } else {
        Set(index, Range::Any());
      }
      break;
    }
    case Opcode::kComparison: {
      const ComparisonOp& comparison = op.Cast<ComparisonOp>();
      Word32Type result = Word32Type::Set({0, 1}, zone_);
      if (comparison.kind == ComparisonOp::Kind::kUnsignedLessThan &&
          comparison.rep == RegisterRepresentation::Word32()) {
        Range lhs = Get(comparison.left());
        Range rhs = Get(comparison.right());
        if (lhs.IsNumeric() && rhs.IsNumeric()) {
          result = WordOperationTyper<32>::UnsignedLessThan(
              lhs.GetNumeric(), rhs.GetNumeric(), zone_);
        }
      }
      Set(index, Range::Numeric(result));
      break;
    }
    case Opcode::kPhi: {
      const PhiOp& phi = op.Cast<PhiOp>();
      if (phi.rep == WordRepresentation::Word32()) {
        Range result = Get(phi.input(0));
        for (size_t i = 1; i < phi.input_count; ++i) {
          result = Range::LeastUpperBound(result, Get(phi.input(i)), zone_);
        }
        Set(index, result);
      } else {
        Set(index, Range::Any());
      }
      break;
    }
    default:
      // TODO(nicohartmann): For the rest we just wipe the information. We need
      // to support more here eventually.
      Set(index, Range::Any());
      break;
  }
}

void RangeAnalysis::RefineBranch(OpIndex index, const BranchOp& op,
                                 bool direction) {
  const Operation& condition = input_graph_.Get(op.condition());
  RefineCondition(op.condition(), condition, direction);
}

void RangeAnalysis::RefineCondition(OpIndex condition_index,
                                    const Operation& condition, bool result) {
  if (const ComparisonOp* comparison = condition.TryCast<ComparisonOp>()) {
    if (comparison->rep == RegisterRepresentation::Word32()) {  // ||
      //        comparison->rep == RegisterRepresentation::Word64()) {
      Typer::BranchRefinements refinements(
          [this](OpIndex index) {
            Range r = Get(index);
            if (r.IsNumeric()) return Type(r.GetNumeric());
            return Type::Any();
          },
          [&](OpIndex index, const Type& refined_type) {
            if (refined_type.IsNone()) {
              TRACE_AA("Refining @" << condition_index << "[" << result
                                    << "]: " << index << " = []" << std::endl);
              Set(index, Range::Empty());
            }
            if (refined_type.IsWord32()) {
              auto refined_range = Range::Numeric(refined_type.AsWord32());
              TRACE_AA("Refining @" << condition_index << "[" << result
                                    << "]: " << index << " = " << refined_range
                                    << std::endl);
              Set(index, refined_range);
            }
          });

      refinements.RefineTypes(*comparison, result, zone_);
    }
  }
}

bool RangeAnalysis::LessThanOrEqual(const Range& lhs, const Range& rhs) const {
  return Range::LessThanOrEqual(lhs, rhs);
}

// NOTE: rhs can be < lhs when we revisit a previously widened range after
// refinement.
RangeAnalysis::Range RangeAnalysis::Widen(const Range& lhs,
                                          const Range& rhs) const {
  return Range::Widen(lhs, rhs, zone_);
}

}  // namespace v8::internal::compiler::turboshaft
