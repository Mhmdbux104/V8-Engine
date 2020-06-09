// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/number-type-narrowing-reducer.h"

#include "src/compiler/js-graph.h"
#include "src/compiler/variable-limit-optimizer.h"

namespace v8 {
namespace internal {
namespace compiler {

NumberTypeNarrowingReducer::NumberTypeNarrowingReducer(
    Editor* editor, JSGraph* jsgraph, JSHeapBroker* broker,
    VariableLimitOptimizer* range_variable_optimizer)
    : AdvancedReducer(editor),
      jsgraph_(jsgraph),
      op_typer_(broker, zone()),
      range_variable_optimizer_(range_variable_optimizer) {}

NumberTypeNarrowingReducer::~NumberTypeNarrowingReducer() = default;

Type NumberTypeNarrowingReducer::TryVariableLimitOptimizer(Node* node,
                                                           Node* cond) {
  Type const node_type = NodeProperties::GetType(node);
  // Only care about integer for now.
  Type const kInteger = Type::Range(-V8_INFINITY, V8_INFINITY, zone());
  if (!node_type.Is(kInteger)) return node_type;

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
  for (Constraint constraint :
       range_variable_optimizer_->getLimitsForNode(branch)) {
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
  new_type = Type::Range(min, max, zone());
  Type original_type = NodeProperties::GetType(node);
  Type restricted = Type::Intersect(new_type, original_type, zone());
  if (!original_type.Is(restricted)) {
    return restricted;
  }
  return node_type;
}

Reduction NumberTypeNarrowingReducer::Reduce(Node* node) {
  DisallowHeapAccess no_heap_access;
  Type new_type = Type::Any();
  switch (node->opcode()) {
    case IrOpcode::kNumberLessThan: {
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

Graph* NumberTypeNarrowingReducer::graph() const { return jsgraph()->graph(); }

Zone* NumberTypeNarrowingReducer::zone() const { return graph()->zone(); }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
