// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/variable-limit-reducer.h"

#include <iomanip>

#include "src/base/small-vector.h"
#include "src/compiler/js-graph.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/simplified-operator.h"

namespace v8 {
namespace internal {
namespace compiler {

// Macro for outputting trace information from representation inference.
#define TRACE(...)                                            \
  do {                                                        \
    if (FLAG_trace_turbo_variable_limit) PrintF(__VA_ARGS__); \
  } while (false)

VariableLimitReducer::VariableLimitReducer(Editor* editor, Graph* graph,
                                           JSHeapBroker* broker,
                                           Zone* temp_zone)
    : AdvancedReducer(editor),
      graph_(graph),
      op_typer_(broker, graph->zone()),
      temp_zone_(temp_zone),
      limits_(graph->NodeCount(), temp_zone),
      reduced_(graph->NodeCount(), temp_zone) {}

VariableLimitReducer::~VariableLimitReducer() = default;

Reduction VariableLimitReducer::Reduce(Node* node) {
  switch (node->opcode()) {
    case IrOpcode::kDead:
      return NoChange();
    case IrOpcode::kMerge:
      return ReduceMerge(node);
    case IrOpcode::kIfFalse:
      return ReduceIf(node, false);
    case IrOpcode::kIfTrue:
      return ReduceIf(node, true);
    case IrOpcode::kLoop:
      return ReduceLoop(node);
    case IrOpcode::kBranch:
      return ReduceBranch(node);
    case IrOpcode::kStart:
      return ReduceStart(node);
    default:
      if (node->op()->ControlOutputCount() > 0) {
        return ReduceOtherControl(node);
      }
      break;
  }
  if (node->opcode() == IrOpcode::kNumberLessThan ||
      node->opcode() == IrOpcode::kSpeculativeNumberLessThan) {
    return ReduceNumberLessThan(node);
  }
  return NoChange();
}

VariableLimitReducer::VariableBound
VariableLimitReducer::TryVariableLimitOptimizer(Node* node, Node* cond) {
  Type const node_type = NodeProperties::GetType(node);
  DCHECK(node_type.Is(Type::PlainNumber()));
  VariableBound bound;
  bound.min = node_type.Min();
  bound.max = node_type.Max();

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
  Type const kInteger = Type::Range(-V8_INFINITY, V8_INFINITY, graph_zone());
  bool const is_integer = node_type.Is(kInteger);

  for (Constraint constraint : limits_.Get(branch)) {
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

Reduction VariableLimitReducer::ReduceNumberLessThan(Node* node) {
  DCHECK(node->opcode() == IrOpcode::kNumberLessThan ||
         node->opcode() == IrOpcode::kSpeculativeNumberLessThan);

  DisallowHeapAccess no_heap_access;

  Type original_type = NodeProperties::GetType(node);
  if (original_type == op_typer_.singleton_true() ||
      original_type == op_typer_.singleton_false())
    return NoChange();
  Type new_type = Type::Any();
  // TODO(turbofan) Reuse the logic from typer.cc (by integrating relational
  // comparisons with the operation typer).
  Type left_type = NodeProperties::GetType(node->InputAt(0));
  Type right_type = NodeProperties::GetType(node->InputAt(1));
  if (left_type.Is(Type::PlainNumber()) && right_type.Is(Type::PlainNumber())) {
    VariableBound left_bound =
        TryVariableLimitOptimizer(node->InputAt(0), node);
    VariableBound right_bound =
        TryVariableLimitOptimizer(node->InputAt(1), node);
    if (left_bound.max < right_bound.min) {
      new_type = op_typer_.singleton_true();
    } else if (left_bound.min >= right_bound.max) {
      new_type = op_typer_.singleton_false();
    }
  }

  Type restricted = Type::Intersect(new_type, original_type, graph_zone());
  if (!original_type.Is(restricted)) {
    NodeProperties::SetType(node, restricted);
    return Changed(node);
  }
  return NoChange();
}

Reduction VariableLimitReducer::ReduceIf(Node* node, bool polarity) {
  // Add the condition to the list arriving from the input branch.
  Node* branch = NodeProperties::GetControlInput(node, 0);
  VariableLimitReducers limits = limits_.Get(branch);
  // If we do not know anything about the predecessor, do not propagate just
  // yet because we will have to recompute anyway once we compute the
  // predecessor.
  if (!reduced_.Get(branch)) {
    return NoChange();
  }
  Node* condition = branch->InputAt(0);
  // Normalize to less than comparison.
  switch (condition->opcode()) {
    case IrOpcode::kJSLessThan:
    case IrOpcode::kNumberLessThan:
    case IrOpcode::kSpeculativeNumberLessThan:
      AddCmpToLimits(&limits, condition, ConstraintKind::kStrict, polarity);
      break;
    case IrOpcode::kJSGreaterThan:
      AddCmpToLimits(&limits, condition, ConstraintKind::kNonStrict, !polarity);
      break;
    case IrOpcode::kJSLessThanOrEqual:
    case IrOpcode::kNumberLessThanOrEqual:
    case IrOpcode::kSpeculativeNumberLessThanOrEqual:
      AddCmpToLimits(&limits, condition, ConstraintKind::kNonStrict, polarity);
      break;
    case IrOpcode::kJSGreaterThanOrEqual:
      AddCmpToLimits(&limits, condition, ConstraintKind::kStrict, !polarity);
      break;
    default:
      break;
  }
  return UpdateLimits(node, limits);
}

void VariableLimitReducer::AddCmpToLimits(VariableLimitReducers* limits,
                                          Node* node, ConstraintKind kind,
                                          bool polarity) {
  Node* left = node->InputAt(0);
  Node* right = node->InputAt(1);
  if (polarity) {
    limits->PushFront(Constraint{left, kind, right}, temp_zone());
  } else {
    kind = (kind == ConstraintKind::kStrict) ? ConstraintKind::kNonStrict
                                             : ConstraintKind::kStrict;
    limits->PushFront(Constraint{right, kind, left}, temp_zone());
  }
}

Reduction VariableLimitReducer::ReduceBranch(Node* node) {
  // Trigger revisits of the IfTrue/IfFalse projections, since they depend on
  // the branch condition.
  for (Node* const use : node->uses()) {
    Revisit(use);
  }

  // Revisit condition.
  Revisit(node->InputAt(0));
  return TakeConditionsFromFirstControl(node);
}

Reduction VariableLimitReducer::ReduceLoop(Node* node) {
  // Here we rely on having only reducible loops:
  // The loop entry edge always dominates the header, so we can just use
  // the information from the loop entry edge.
  return TakeConditionsFromFirstControl(node);
}

Reduction VariableLimitReducer::ReduceMerge(Node* node) {
  // Merge the limits of all incoming edges.
  VariableLimitReducers conditions = limits_.Get(node->InputAt(0));
  for (int i = 1; i < node->InputCount(); i++) {
    conditions.ResetToCommonAncestor(limits_.Get(node->InputAt(i)));
  }
  return UpdateLimits(node, conditions);
}

Reduction VariableLimitReducer::ReduceStart(Node* node) {
  return UpdateLimits(node, {});
}

Reduction VariableLimitReducer::ReduceOtherControl(Node* node) {
  DCHECK_EQ(1, node->op()->ControlInputCount());
  return TakeConditionsFromFirstControl(node);
}

Reduction VariableLimitReducer::TakeConditionsFromFirstControl(Node* node) {
  // We just propagate the information from the control input (ideally,
  // we would only revisit control uses if there is change).
  Node* input = NodeProperties::GetControlInput(node, 0);
  if (!reduced_.Get(input)) return NoChange();
  return UpdateLimits(node, limits_.Get(input));
}

Reduction VariableLimitReducer::UpdateLimits(
    Node* node, VariableLimitReducers variable_limits) {
  // Only signal that the node has Changed if the condition information has
  // changed.
  if (reduced_.Set(node, true) | limits_.Set(node, variable_limits)) {
    return Changed(node);
  }
  return NoChange();
}

Zone* VariableLimitReducer::graph_zone() { return graph()->zone(); }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
