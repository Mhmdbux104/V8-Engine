// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/instructions.h"
#include "src/torque/cfg.h"
#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

#define TORQUE_INSTRUCTION_BOILERPLATE_DEFINITIONS(Name)        \
  const InstructionKind Name::kKind = InstructionKind::k##Name; \
  std::unique_ptr<InstructionBase> Name::Clone() const {        \
    return std::unique_ptr<InstructionBase>(new Name(*this));   \
  }                                                             \
  void Name::Assign(const InstructionBase& other) {             \
    *this = static_cast<const Name&>(other);                    \
  }
TORQUE_INSTRUCTION_LIST(TORQUE_INSTRUCTION_BOILERPLATE_DEFINITIONS)
#undef TORQUE_INSTRUCTION_BOILERPLATE_DEFINITIONS

void PeekInstruction::TypeInstruction(Stack<const Type*>* stack,
                                      ControlFlowGraph* cfg) const {
  stack->Push(stack->Peek(slot));
}

void PokeInstruction::TypeInstruction(Stack<const Type*>* stack,
                                      ControlFlowGraph* cfg) const {
  stack->Poke(slot, stack->Pop());
}

void DropInstruction::TypeInstruction(Stack<const Type*>* stack,
                                      ControlFlowGraph* cfg) const {
  stack->DropSlots(deleted_slots, preserved_slots);
}

void ParameterInstruction::TypeInstruction(Stack<const Type*>* stack,
                                           ControlFlowGraph* cfg) const {
  stack->Push(cfg->Parameter(parameter_index).type);
}

void PushUninitializedInstruction::TypeInstruction(
    Stack<const Type*>* stack, ControlFlowGraph* cfg) const {
  stack->Push(TypeOracle::GetUninitializedType());
}

void PushCodePointerInstruction::TypeInstruction(Stack<const Type*>* stack,
                                                 ControlFlowGraph* cfg) const {
  stack->Push(type);
}

void CallCsaMacroInstruction::TypeInstruction(Stack<const Type*>* stack,
                                              ControlFlowGraph* cfg) const {
  std::vector<const Type*> parameter_types =
      LowerParameterTypes(declaration->signature.parameters);
  for (intptr_t i = arguments.size() - 1; i >= 0; --i) {
    if (arguments[i] == base::nullopt) {
      const Type* arg_type = stack->Pop();
      const Type* parameter_type = parameter_types.back();
      parameter_types.pop_back();
      if (arg_type != parameter_type) {
        ReportError("parameter ", i, ": expected type ", *parameter_type,
                    " but found type ", *arg_type);
      }
    }
  }
  if (!parameter_types.empty()) ReportError("missing arguments");

  stack->PushMany(LowerType(declaration->signature.return_type));
}

void CallCsaMacroAndBranchInstruction::TypeInstruction(
    Stack<const Type*>* stack, ControlFlowGraph* cfg) const {
  std::vector<const Type*> parameter_types =
      LowerParameterTypes(declaration->signature.parameters);
  for (intptr_t i = arguments.size() - 1; i >= 0; --i) {
    if (arguments[i] == base::nullopt) {
      const Type* arg_type = stack->Pop();
      const Type* parameter_type = parameter_types.back();
      parameter_types.pop_back();
      if (arg_type != parameter_type) {
        ReportError("parameter ", i, ": expected type ", *parameter_type,
                    " but found type ", *arg_type);
      }
    }
  }
  if (!parameter_types.empty()) ReportError("missing arguments");

  if (labels.size() != declaration->signature.labels.size()) {
    ReportError("wrong number of labels");
  }
  for (size_t i = 0; i < labels.size(); ++i) {
    Stack<const Type*> continuation_stack = *stack;
    continuation_stack.PushMany(
        LowerParameterTypes(declaration->signature.labels[i].types));
    labels[i]->SetInputTypes(std::move(continuation_stack));
  }

  if (declaration->signature.return_type != TypeOracle::GetVoidType()) {
    Stack<const Type*> return_stack = *stack;
    return_stack.Push(declaration->signature.return_type);
    if (return_continuation == base::nullopt) {
      ReportError("missing return continuation.");
    }
    (*return_continuation)->SetInputTypes(return_stack);
  } else {
    if (return_continuation != base::nullopt) {
      ReportError("unreachable return continuation.");
    }
  }
}

void CallBuiltinInstruction::TypeInstruction(Stack<const Type*>* stack,
                                             ControlFlowGraph* cfg) const {
  std::vector<const Type*> argument_types = stack->PopMany(argc);
  if (argument_types !=
      LowerParameterTypes(declaration->signature.parameters.types)) {
    ReportError("wrong argument types");
  }
  stack->PushMany(LowerType(declaration->signature.return_type));
}

void CallBuiltinPointerInstruction::TypeInstruction(
    Stack<const Type*>* stack, ControlFlowGraph* cfg) const {
  std::vector<const Type*> argument_types = stack->PopMany(argc);
  const FunctionPointerType* f = FunctionPointerType::DynamicCast(stack->Pop());
  if (!f) ReportError("expected function pointer type");
  if (argument_types != LowerParameterTypes(f->parameter_types())) {
    ReportError("wrong argument types");
  }
  stack->PushMany(LowerType(f->return_type()));
}

void CallRuntimeInstruction::TypeInstruction(Stack<const Type*>* stack,
                                             ControlFlowGraph* cfg) const {
  std::vector<const Type*> argument_types = stack->PopMany(argc);
  if (argument_types !=
      LowerParameterTypes(declaration->signature.parameters.types)) {
    ReportError("wrong argument types");
  }
  stack->PushMany(LowerType(declaration->signature.return_type));
}

void BranchInstruction::TypeInstruction(Stack<const Type*>* stack,
                                        ControlFlowGraph* cfg) const {
  const Type* condition_type = stack->Pop();
  if (condition_type != TypeOracle::GetBoolType()) {
    ReportError("condition has to have type bool");
  }
  if_true->SetInputTypes(*stack);
  if_false->SetInputTypes(*stack);
}

void GotoInstruction::TypeInstruction(Stack<const Type*>* stack,
                                      ControlFlowGraph* cfg) const {
  destination->SetInputTypes(*stack);
}

void ReturnInstruction::TypeInstruction(Stack<const Type*>* stack,
                                        ControlFlowGraph* cfg) const {
  cfg->SetReturnType(stack->Pop());
}

void PrintConstantStringInstruction::TypeInstruction(
    Stack<const Type*>* stack, ControlFlowGraph* cfg) const {}

void DebugBreakInstruction::TypeInstruction(Stack<const Type*>* stack,
                                            ControlFlowGraph* cfg) const {}

}  // namespace torque
}  // namespace internal
}  // namespace v8
