// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/type-narrowing-reducer.h"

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

Type TypeNarrowingReducer::TryVariableLimitOptimizer(Node* node, Node* cond) {
  Type const node_type = NodeProperties::GetType(node);
  if (!FLAG_turbo_variable_limit) return node_type;
  // Only care about integer for now.
  Type const kInteger = Type::Range(-V8_INFINITY, V8_INFINITY, zone());
  if (!variable_limit_optimizer_ || !node_type.Is(kInteger)) return node_type;

  // Node is number less than, use as condition at branch.
  Node* branch = nullptr;
  for (Edge edge : cond->use_edges()) {
    Node* use = edge.from();
    if (use->opcode() == IrOpcode::kBranch && use->InputAt(0) == cond) {
      branch = use;
      break;
    }
  }
  if (!branch) return node_type;

  Type new_type = Type::Any();
  double min = node_type.Min();
  double max = node_type.Max();
  DCHECK_NOT_NULL(variable_limit_optimizer_);
  for (Constraint constraint :
       variable_limit_optimizer_->getLimitsForNode(branch)) {
    if (constraint.left == node) {
      // Upper bound.
      Node* bound = constraint.right;
      if (!NodeProperties::IsTyped(bound)) continue;
      Type const bound_type = NodeProperties::GetType(bound);
      // If the type is not an integer, just skip the bound.
      if (!bound_type.Is(kInteger)) continue;
      double max_bound = bound_type.Max();
      if (constraint.kind == ConstraintKind::kStrict) {
        max_bound -= 1;
      }
      max = std::min(max, max_bound);
    } else if (constraint.right == node) {
      // Lower bound.
      Node* bound = constraint.left;
      if (!NodeProperties::IsTyped(bound)) continue;
      Type const bound_type = NodeProperties::GetType(bound);
      // If the type is not an integer, just skip the bound.
      if (!bound_type.Is(kInteger)) continue;
      double min_bound = bound_type.Min();
      if (constraint.kind == ConstraintKind::kStrict) {
        min_bound += 1;
      }
      min = std::max(min, min_bound);
    }
  }
  // TODO(duongn): need a better handle.
  if (min > max) return node_type;

  new_type = Type::Range(min, max, zone());
  Type original_type = NodeProperties::GetType(node);
  Type restricted = Type::Intersect(new_type, original_type, zone());
  if (!original_type.Is(restricted)) {
    return restricted;
  }
  return node_type;
}

Reduction TypeNarrowingReducer::Reduce(Node* node) {
  DisallowHeapAccess no_heap_access;

  Type new_type = Type::Any();

  switch (node->opcode()) {
    case IrOpcode::kNumberLessThan: {
      // TODO(turbofan) Reuse the logic from typer.cc (by integrating relational
      // comparisons with the operation typer).
      Type left_type = TryVariableLimitOptimizer(node->InputAt(0), node);
      Type right_type = TryVariableLimitOptimizer(node->InputAt(1), node);
      if (left_type.Is(Type::PlainNumber()) &&
          right_type.Is(Type::PlainNumber())) {
        if (left_type.Max() < right_type.Min()) {
          new_type = op_typer_.singleton_true();
        } else if (left_type.Min() >= right_type.Max()) {
          new_type = op_typer_.singleton_false();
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
