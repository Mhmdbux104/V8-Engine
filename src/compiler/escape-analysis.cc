// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/escape-analysis.h"

#include "src/bootstrapper.h"
#include "src/compiler/linkage.h"
#include "src/compiler/node-matchers.h"
#include "src/compiler/operator-properties.h"
#include "src/compiler/simplified-operator.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {
namespace compiler {

#ifdef DEBUG
thread_local int TraceScope::depth = 0;
#endif

VariableStates::State VariableStates::MergeInputs(Node* effect_phi) {
  DCHECK(effect_phi->opcode() == IrOpcode::kEffectPhi);
  int arity = effect_phi->op()->EffectInputCount();
  Node* control = NodeProperties::GetControlInput(effect_phi, 0);
  TRACE("control: %s#%d\n", control->op()->mnemonic(), control->id());
  bool is_loop = control->opcode() == IrOpcode::kLoop;
  std::vector<Node*> buffer;
  buffer.reserve(arity + 1);

  State result = table_[NodeProperties::GetEffectInput(effect_phi, 0)];
  for (auto pair : result) {
    if (Node* value = pair.second) {
      Variable var = pair.first;
      TRACE("var %i:\n", var.id_);
      buffer.clear();
      buffer.push_back(value);
      bool identical_inputs = true;
      int num_defined_inputs = 1;
      TRACE("  input 0: %s#%d\n", value->op()->mnemonic(), value->id());
      for (int i = 1; i < arity; ++i) {
        Node* next_value =
            table_[NodeProperties::GetEffectInput(effect_phi, i)][var];
        if (next_value != value) identical_inputs = false;
        if (next_value != nullptr) {
          num_defined_inputs++;
          TRACE("  input %i: %s#%d\n", i, next_value->op()->mnemonic(),
                next_value->id());
        } else {
          TRACE("  input %i: nullptr\n", i);
        }
        buffer.push_back(next_value);
      }

      Type* phi_type = Type::None();
      for (Node* input : buffer) {
        if (input) {
          Type* input_type = NodeProperties::GetType(input);
          phi_type = Type::Union(phi_type, input_type, graph_->zone());
        }
      }

      Node* old_value = table_[effect_phi][var];
      if (old_value) {
        TRACE("  old: %s#%d\n", old_value->op()->mnemonic(), old_value->id());
      } else {
        TRACE("  old: nullptr\n");
      }
      if (old_value && old_value->opcode() == IrOpcode::kPhi &&
          NodeProperties::GetControlInput(old_value, 0) == control) {
        // Since a phi node can never dominate its control node,
        // [old_value] cannot originate from the inputs. Thus [old_value]
        // must have been created by this reducer.
        for (int i = 0; i < arity; ++i) {
          // This change cannot affect the rest of the reducer, so there is no
          // need to revisit.
          NodeProperties::ReplaceValueInput(
              old_value, buffer[i] ? buffer[i] : graph_->Dead(), i);
          NodeProperties::SetType(old_value, phi_type);
        }
        result[var] = old_value;
      } else {
        if (num_defined_inputs == 1 && is_loop) {
          DCHECK(arity == 2);
          result[var] = value;
        } else if (num_defined_inputs < arity) {
          result[var] = nullptr;
        } else {
          DCHECK(num_defined_inputs == arity);
          if (identical_inputs) {
            result[var] = value;
          } else {
            TRACE("Creating new phi\n");
            buffer.push_back(control);
            Node* phi = graph_->graph()->NewNode(
                graph_->common()->Phi(MachineRepresentation::kTagged, arity),
                arity + 1, &buffer.front());
            NodeProperties::SetType(phi, phi_type);
            reducer_->AddRoot(phi);
            result[var] = phi;
          }
        }
      }
#ifdef DEBUG
      if (Node* result_node = result[var]) {
        TRACE("  result: %s#%d\n", result_node->op()->mnemonic(),
              result_node->id());
      } else {
        TRACE("  result: nullptr\n");
      }
#endif
    }
  }
  return result;
}

void EscapeAnalysis::ReduceNode(const Operator* op,
                                EscapeAnalysisState::Scope* current) {
  switch (op->opcode()) {
    case IrOpcode::kAllocate: {
      if (!current->GetVirtualObject()) {
        NumberMatcher size(current->ValueInput(0));
        if (size.HasValue()) {
          current->SetVirtualObject(NewVirtualObject(size.Value()));
        } else {
          break;
        }
      }
      // Initialize with dead nodes as a sentinel for uninitialized memory.
      const VirtualObject* vobject = current->GetVirtualObject();
      for (Variable field : *vobject) {
        current->Set(field, jsgraph()->Dead());
      }
      break;
    }
    case IrOpcode::kFinishRegion:
      current->SetVirtualObject(current->ValueInput(0));
      break;
    case IrOpcode::kStoreField: {
      Node* object = current->ValueInput(0);
      Node* value = current->ValueInput(1);
      const VirtualObject* vobject = current->GetVirtualObject(object);
      if (vobject && !vobject->HasEscaped()) {
        FieldAccess access = FieldAccessOf(op);
        Variable var = vobject->FieldAt(access.offset);
        current->Set(var, value);
      } else {
        current->SetEscaped(value);
      }
      break;
    }
    case IrOpcode::kLoadField: {
      Node* object = current->ValueInput(0);
      if (const VirtualObject* vobject = current->GetVirtualObject(object)) {
        Node* replacement = nullptr;
        if (!vobject->HasEscaped()) {
          FieldAccess access = FieldAccessOf(op);
          Variable var = vobject->FieldAt(access.offset);
          if (var != Variable::Invalid()) {
            replacement = current->Get(var);
          } else {
            // TODO(tebbi): At the moment, we mark objects as escaping if there
            // is a load from an invalid location to avoid dead nodes. This is a
            // workaround that should be removed once we can handle dead nodes
            // everywhere.
            current->SetEscaped(object);
          }
        }
        current->SetCurrentReplacement(replacement);
      }
      break;
    }
    case IrOpcode::kTypeGuard: {
      current->SetCurrentReplacement(current->ValueInput(0));
    }
    case IrOpcode::kReferenceEqual: {
      Node* left = current->ValueInput(0);
      Node* right = current->ValueInput(1);
      const VirtualObject* left_object = current->GetVirtualObject(left);
      const VirtualObject* right_object = current->GetVirtualObject(right);
      Node* replacement = nullptr;
      if (left_object && !left_object->HasEscaped()) {
        if (right_object && !right_object->HasEscaped() &&
            left_object->id() == right_object->id()) {
          replacement = jsgraph()->TrueConstant();
        } else {
          replacement = jsgraph()->FalseConstant();
        }
      } else if (right_object && !right_object->HasEscaped()) {
        replacement = jsgraph()->FalseConstant();
      }
      current->SetCurrentReplacement(replacement);
      break;
    }
    case IrOpcode::kStateValues:
    case IrOpcode::kFrameState:
      // safe usages
      break;
    default: {
      int value_input_count = op->ValueInputCount();
      for (int i = 0; i < value_input_count; ++i) {
        Node* input = current->ValueInput(i);
        current->SetEscaped(input);
      }
      if (OperatorProperties::HasContextInput(op)) {
        current->SetEscaped(current->ContextInput());
      }
      break;
    }
  }
}

EscapeAnalysis::Reduction EscapeAnalysis::Reduce(Node* node) {
  const Operator* op = node->op();
  TRACE("Reducing %s#%d\n", op->mnemonic(), node->id());

  EscapeAnalysisState::Scope current(this, node);
  ReduceNode(op, &current);
  return current.reduction();
}

void EffectGraphReducer::ReduceFrom(Node* node) {
  switch (state_.Get(node)) {
    case State::kVisited:
    case State::kOnStack:
      return;
    case State::kUnvisited:
    case State::kRevisit: {
      state_.Set(node, State::kOnStack);
      for (Node* input : node->inputs()) {
        ReduceFrom(input);
      }
      Reduction reduction = Reduce(node);
      for (Edge edge : node->use_edges()) {
        Node* use = edge.from();
        if (NodeProperties::IsEffectEdge(edge)) {
          if (reduction.effect_changed()) Revisit(use);
        } else {
          if (reduction.value_changed()) Revisit(use);
        }
      }
      state_.Set(node, State::kVisited);
      while (!revisit_.empty()) {
        Node* to_revisit = revisit_.top();
        revisit_.pop();
        ReduceFrom(to_revisit);
      }
    }
  }
}
void EffectGraphReducer::Revisit(Node* node) {
  if (state_.Get(node) == State::kVisited) {
    TRACE("  Queueing for revisit: %s#%d\n", node->op()->mnemonic(),
          node->id());
    state_.Set(node, State::kRevisit);
    revisit_.push(node);
  } else {
    const char* state;
    switch (state_.Get(node)) {
      case State::kUnvisited:
        state = "kUnivisited";
        break;
      case State::kRevisit:
        state = "kRevisit";
        break;
      case State::kOnStack:
        state = "kOnStack";
        break;
      case State::kVisited:
        state = "kVisited";
        break;
    }
    TRACE("  Use %s#%d is currently %s\n", node->op()->mnemonic(), node->id(),
          state);
  }
}
}  // namespace compiler
}  // namespace internal
}  // namespace v8
