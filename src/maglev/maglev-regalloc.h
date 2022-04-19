// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_REGALLOC_H_
#define V8_MAGLEV_MAGLEV_REGALLOC_H_

#include "src/codegen/reglist.h"
#include "src/compiler/backend/instruction.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"
#include "src/maglev/maglev-regalloc-data.h"

namespace v8 {
namespace internal {
namespace maglev {

class MaglevCompilationUnit;
class MaglevPrintingVisitor;
class MergePointRegisterState;

template <typename T>
struct AllocatableRegisters {
  static constexpr RegListBase<T> kRegisters;
};

template <>
constexpr RegList AllocatableRegisters<Register>::kRegisters =
    kAllocatableGeneralRegisters;
template <>
constexpr DoubleRegList AllocatableRegisters<DoubleRegister>::kRegisters =
    kAllocatableDoubleRegisters;

template <typename RegisterT>
class RegisterListState {
 public:
  static constexpr bool kIsGeneralRegister =
      std::is_same<Register, RegisterT>();
  static constexpr bool kIsDoubleRegister =
      std::is_same<DoubleRegister, RegisterT>();

  static_assert(
      kIsGeneralRegister || kIsDoubleRegister,
      "RegisterListState should be used only for Register and DoubleRegister.");

  using RegList = RegListBase<RegisterT>;

  static constexpr RegList kAllocatableRegisters =
      AllocatableRegisters<RegisterT>::kRegisters;
  static constexpr RegList kEmptyRegList = {};

  RegList used() const {
    // Only allocatable registers should be free.
    DCHECK_EQ(free_, free_ & kAllocatableRegisters);
    return kAllocatableRegisters ^ free_;
  }

  bool HasFreeRegister() const { return free_ != kEmptyRegList; }

  bool IsFree(RegisterT reg) const { return free_.has(reg); }

  RegisterT PopFirstFree() { return free_.PopFirst(); }

  void Free(ValueNode* node) {
    RegList list = node->ClearRegisters<RegisterT>();
    DCHECK_EQ(free_ & list, kEmptyRegList);
    free_ |= list;
  }
  // TODO(victorgomes): check if we really need this function!
  void Free(RegisterT reg) { free_.set(reg); }
  RegisterT FreeSome();

  void ClearState() {
    while (used() != kEmptyRegList) {
      RegisterT reg = used().first();
      ValueNode* node = GetValue(reg);
      Free(node);
      DCHECK(!used().has(reg));
    }
    // All registers should be free now.
    DCHECK_EQ(free_, kAllocatableRegisters);
  }

  void SetValue(RegisterT reg, ValueNode* node) {
    DCHECK(!free_.has(reg));
    values_[reg.code()] = node;
    node->AddRegister(reg);
  }
  ValueNode* GetValue(RegisterT reg) const {
    DCHECK(!free_.has(reg));
    ValueNode* node = values_[reg.code()];
    DCHECK_NOT_NULL(node);
    return node;
  }

  compiler::InstructionOperand TryAllocateRegister(ValueNode* node);

  void PrintUsed(bool& first, std::ostream& os) const;

 private:
  // std::vector<int> future_uses_[RegisterT::kNumRegisters];
  ValueNode* values_[RegisterT::kNumRegisters];
  RegList free_ = kAllocatableRegisters;
};

class StraightForwardRegisterAllocator {
 public:
  StraightForwardRegisterAllocator(MaglevCompilationUnit* compilation_unit,
                                   Graph* graph);
  ~StraightForwardRegisterAllocator();

  int stack_slots() const { return top_of_stack_; }

 private:
  RegisterListState<Register> registers_;
  RegisterListState<DoubleRegister> double_registers_;

  bool HasFreeRegister(bool use_double_register) const {
    if (use_double_register) return double_registers_.HasFreeRegister();
    return registers_.HasFreeRegister();
  }

  void ComputePostDominatingHoles(Graph* graph);
  void AllocateRegisters(Graph* graph);

  void PrintLiveRegs() const;

  void UpdateUse(Input* input) { return UpdateUse(input->node(), input); }
  void UpdateUse(ValueNode* node, InputLocation* input_location);
  void UpdateUse(const EagerDeoptInfo& deopt_info);
  void UpdateUse(const LazyDeoptInfo& deopt_info);

  void AddMoveBeforeCurrentNode(compiler::AllocatedOperand source,
                                compiler::AllocatedOperand target);

  template <typename RegisterT>
  void DropRegisterValue(RegisterListState<RegisterT>& registers,
                         RegisterT reg);
  void DropRegisterValue(Register reg);
  void DropRegisterValue(DoubleRegister reg);

  void FreeSomeRegister(bool use_double_register);

  compiler::InstructionOperand TryAllocateRegister(ValueNode* node);

  // void AllocateControlNode(ControlNode* node, BasicBlock* block);
  // void AllocateNode(Node* node);
  // void AllocateNodeResult(ValueNode* node);
  // void AssignInput(Input& input);
  // void AssignTemporaries(NodeBase* node);
  // void TryAllocateToInput(Phi* phi);

  std::vector<int> future_register_uses_[Register::kNumRegisters];
  ValueNode* register_values_[Register::kNumRegisters];

  int top_of_stack_ = 0;
  RegList free_registers_ = kAllocatableGeneralRegisters;

  RegList used_registers() const {
    // Only allocatable registers should be free.
    DCHECK_EQ(free_registers_, free_registers_ & kAllocatableGeneralRegisters);
    return kAllocatableGeneralRegisters ^ free_registers_;
  }

  void FreeRegisters(ValueNode* node) {
    RegList list = node->ClearRegisters<Register>();
    DCHECK_EQ(free_registers_ & list, kEmptyRegList);
    free_registers_ |= list;
  }
  void FreeRegister(Register reg) { free_registers_.set(reg); }

  ValueNode* GetRegisterValue(Register reg) const {
    DCHECK(!free_registers_.has(reg));
    ValueNode* node = register_values_[reg.code()];
    DCHECK_NOT_NULL(node);
    return node;
  }

  void AllocateControlNode(ControlNode* node, BasicBlock* block);
  void AllocateNode(Node* node);
  void AllocateNodeResult(ValueNode* node);
  void AssignInput(Input& input);
  void AssignTemporaries(NodeBase* node);
  void TryAllocateToInput(Phi* phi);

  void AllocateSpillSlot(ValueNode* node);
  void Spill(ValueNode* node);
  void SpillAndClearRegisters();
  void SpillRegisters();

  compiler::AllocatedOperand AllocateRegister(ValueNode* node);
  compiler::AllocatedOperand ForceAllocate(Register reg, ValueNode* node);
  void SetRegister(Register reg, ValueNode* node);

  void InitializeRegisterValues(MergePointRegisterState& target_state);
  void EnsureInRegister(MergePointRegisterState& target_state,
                        ValueNode* incoming);

  void InitializeBranchTargetRegisterValues(ControlNode* source,
                                            BasicBlock* target);
  void InitializeConditionalBranchRegisters(ConditionalControlNode* source,
                                            BasicBlock* target);
  void MergeRegisterValues(ControlNode* control, BasicBlock* target,
                           int predecessor_id);

  MaglevGraphLabeller* graph_labeller() const {
    return compilation_unit_->graph_labeller();
  }

  MaglevCompilationUnit* compilation_unit_;
  std::unique_ptr<MaglevPrintingVisitor> printing_visitor_;
  BlockConstIterator block_it_;
  NodeIterator node_it_;
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_REGALLOC_H_
