// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/type-narrowing-reducer.h"

#include <iomanip>

#include "src/compiler/js-graph.h"
#include "src/compiler/variable-limit-optimizer.h"

namespace v8 {
namespace internal {
namespace compiler {

TypeNarrowingReducer::TypeNarrowingReducer(
    Editor* editor, JSGraph* jsgraph, JSHeapBroker* broker,
    VariableLimitOptimizer* variable_limit_optimizer)
    : AdvancedReducer(editor),
      jsgraph_(jsgraph),
      op_typer_(broker, zone()),
      variable_limit_optimizer_(variable_limit_optimizer) {}

TypeNarrowingReducer::~TypeNarrowingReducer() = default;

TypeNarrowingReducer::VariableBound
TypeNarrowingReducer::TryVariableLimitOptimizer(Node* node, Node* cond) {
  Type const node_type = NodeProperties::GetType(node);
  DCHECK(node_type.Is(Type::PlainNumber()));
  VariableBound bound;
  bound.min = node_type.Min();
  bound.max = node_type.Max();
  if (!FLAG_turbo_variable_limit) return bound;

  // Node is number less than, use as condition at branch.
  Node* branch = nullptr;
  for (Edge edge : cond->use_edges()) {
    Node* use = edge.from();
    if (use->opcode() == IrOpcode::kBranch && use->InputAt(0) == cond) {
      branch = use;
      break;
    }
  }
  if (!branch) return bound;

  // Only care about integer for now.
  Type const kInteger = Type::Range(-V8_INFINITY, V8_INFINITY, zone());
  bool const is_integer = node_type.Is(kInteger);

  DCHECK_NOT_NULL(variable_limit_optimizer_);
  for (Constraint constraint :
       variable_limit_optimizer_->getLimitsForNode(branch)) {
    if (constraint.left == node) {
      // Upper bound.
      Node* upper_bound = constraint.right;
      if (!NodeProperties::IsTyped(upper_bound)) continue;
      Type const bound_type = NodeProperties::GetType(upper_bound);
      // If the type is not a number, just skip the bound.
      if (!bound_type.Is(Type::PlainNumber())) continue;
      double bound_type_max = bound_type.Max();
      // Be conservative if it is not integer.
      if (is_integer && bound_type.Is(kInteger) &&
          constraint.kind == ConstraintKind::kStrict) {
        bound_type_max -= 1;
      }
      bound.max = std::min(bound.max, bound_type_max);
    } else if (constraint.right == node) {
      // Lower bound.
      Node* lower_bound = constraint.left;
      if (!NodeProperties::IsTyped(lower_bound)) continue;
      Type const bound_type = NodeProperties::GetType(lower_bound);
      if (!bound_type.Is(Type::PlainNumber())) continue;
      double bound_type_min = bound_type.Min();
      // Be conservative if it is not integer.
      if (is_integer && bound_type.Is(kInteger) &&
          constraint.kind == ConstraintKind::kStrict) {
        bound_type_min += 1;
      }
      bound.min = std::max(bound.min, bound_type_min);
    }
  }
  if (FLAG_trace_turbo_variable_limit) {
    StdoutStream{} << std::setprecision(10) << "variable bounds "
                   << "for node " << *node << " in branch " << *branch << ": ("
                   << bound.min << ", " << bound.max << ")\n";
  }

  return bound;
}

Reduction TypeNarrowingReducer::Reduce(Node* node) {
  DisallowHeapAccess no_heap_access;

  Type new_type = Type::Any();

  switch (node->opcode()) {
    case IrOpcode::kSpeculativeNumberLessThan:
    case IrOpcode::kNumberLessThan: {
      // TODO(turbofan) Reuse the logic from typer.cc (by integrating relational
      // comparisons with the operation typer).
      Type left_type = NodeProperties::GetType(node->InputAt(0));
      Type right_type = NodeProperties::GetType(node->InputAt(1));
      if (left_type.Is(Type::PlainNumber()) &&
          right_type.Is(Type::PlainNumber())) {
        VariableBound left_bound =
            TryVariableLimitOptimizer(node->InputAt(0), node);
        VariableBound right_bound =
            TryVariableLimitOptimizer(node->InputAt(1), node);
        if (left_bound.max < right_bound.min) {
          new_type = op_typer_.singleton_true();
        } else if (left_bound.min >= right_bound.max) {
          new_type = op_typer_.singleton_false();
        }
        if (FLAG_trace_turbo_variable_limit &&
            (new_type == op_typer_.singleton_true() ||
             new_type == op_typer_.singleton_false()) &&
            new_type != NodeProperties::GetType(node)) {
          StdoutStream{} << "Optimize away node " << *node << "\n";
        }
      }
      break;
    }

    case IrOpcode::kTypeGuard: {
      new_type = op_typer_.TypeTypeGuard(
          node->op(), NodeProperties::GetType(node->InputAt(0)));
      break;
    }

#define DECLARE_CASE(Name)                                                \
  case IrOpcode::k##Name: {                                               \
    new_type = op_typer_.Name(NodeProperties::GetType(node->InputAt(0)),  \
                              NodeProperties::GetType(node->InputAt(1))); \
    break;                                                                \
  }
      SIMPLIFIED_NUMBER_BINOP_LIST(DECLARE_CASE)
      DECLARE_CASE(SameValue)
#undef DECLARE_CASE

#define DECLARE_CASE(Name)                                                \
  case IrOpcode::k##Name: {                                               \
    new_type = op_typer_.Name(NodeProperties::GetType(node->InputAt(0))); \
    break;                                                                \
  }
      SIMPLIFIED_NUMBER_UNOP_LIST(DECLARE_CASE)
      DECLARE_CASE(ToBoolean)
#undef DECLARE_CASE

    default:
      return NoChange();
  }

  Type original_type = NodeProperties::GetType(node);
  Type restricted = Type::Intersect(new_type, original_type, zone());
  if (!original_type.Is(restricted)) {
    NodeProperties::SetType(node, restricted);
    return Changed(node);
  }
  return NoChange();
}

Graph* TypeNarrowingReducer::graph() const { return jsgraph()->graph(); }

Zone* TypeNarrowingReducer::zone() const { return graph()->zone(); }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
