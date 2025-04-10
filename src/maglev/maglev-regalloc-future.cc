// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-regalloc-future.h"

#include <deque>
#include <sstream>
#include <type_traits>
#include <utility>

#include "src/base/bits.h"
#include "src/base/logging.h"
#include "src/codegen/machine-type.h"
#include "src/codegen/register.h"
#include "src/codegen/reglist.h"
#include "src/compiler/backend/instruction.h"
#include "src/heap/parked-scope.h"
#include "src/interpreter/bytecode-register.h"
#include "src/maglev/maglev-code-gen-state.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-compilation-unit.h"
#include "src/maglev/maglev-graph-labeller.h"
#include "src/maglev/maglev-graph-printer.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir-inl.h"
#include "src/maglev/maglev-ir.h"
#include "src/maglev/maglev-regalloc-data.h"
#include "src/zone/zone-containers.h"

#ifdef V8_TARGET_ARCH_ARM
#include "src/codegen/arm/register-arm.h"
#elif V8_TARGET_ARCH_ARM64
#include "src/codegen/arm64/register-arm64.h"
#elif V8_TARGET_ARCH_RISCV64
#include "src/codegen/riscv/register-riscv.h"
#elif V8_TARGET_ARCH_X64
#include "src/codegen/x64/register-x64.h"
#elif V8_TARGET_ARCH_S390X
#include "src/codegen/s390/register-s390.h"
#else
#error "Maglev does not supported this architecture."
#endif

namespace v8 {
namespace internal {

namespace maglev {

namespace {
struct ReverseBBId {
  bool operator()(const BasicBlock* a, const BasicBlock* b) const {
    return b->id() < a->id();
  }
};
}  // namespace

ExperimentalRegisterAllocator::ExperimentalRegisterAllocator(
    MaglevCompilationInfo* compilation_info, Graph* graph)
    : graph_(graph), pending_gaps_(graph->max_block_id()) {
  // TODO, there must be a better way...
  for (auto reg : AllocatableRegisters<Register>::kRegisters) {
    if (reg.code() > max_reg_num_) max_reg_num_ = reg.code();
  }
  pending_register_reservation_initial_state_.resize(max_reg_num_ + 1,
                                                     kBlockedRegister);
  for (auto reg : AllocatableRegisters<Register>::kRegisters) {
    pending_register_reservation_initial_state_[reg.code()] = kInvalidNodeId;
  }
}

compiler::AllocatedOperand ExperimentalRegisterAllocator::ForceAllocate(
    Register reg, ValueNode* node, NodeBase* pos) {
  DCHECK(!node->use_double_register());
  ClobberReg(reg, node->id());
  blocked_.set(reg);
  return compiler::AllocatedOperand(compiler::LocationOperand::REGISTER,
                                    node->GetMachineRepresentation(),
                                    reg.code());
}

void ExperimentalRegisterAllocator::DumpState(
    PendingRegisters* pending_register) {
  if (!pending_register) pending_register = pending_register_;
  std::cout << "                  [ pend: ";
  for (auto p : *pending_register) {
    std::cout << p.first << "=" << Register::from_code(p.second.temp_reg)
              << ", ";
  }
  std::cout << "\n";
}

ExperimentalRegisterAllocator::PendingRegisters::iterator
ExperimentalRegisterAllocator::UpdatePendingRegister(NodeBase* node,
                                                     Input& input) {
  // TODO(olivf): If the input does not require a register and the input is
  // loadable and not in a register we should load it from there instead.

  NodeIdT input_id = input.node()->id();
  auto pending = pending_register_->find(input.node()->id());
  if (pending == pending_register_->end()) {
    // TODO(olivf): Fine-tune these heuristics on consuming hints.
    std::list<Register> hint;
    if (!(v8_flags.maglev_regalloc_stress & 1)) {
      Register h = input.node()->GetRegisterHint<Register>();
      if (h != no_reg) {
        hint.push_back(h);
      }
    }
    if (!(v8_flags.maglev_regalloc_stress & 2)) {
      if (input.operand().IsAllocated()) {
        hint.push_back(
            compiler::AllocatedOperand::cast(input.operand()).GetRegister());
      } else if (compiler::UnallocatedOperand::cast(input.operand())
                     .HasFixedPolicy()) {
        hint.push_back(Register::from_code(
            compiler::UnallocatedOperand::cast(input.operand())
                .fixed_register_index()));
      }
    }
    if (input.operand().IsAllocated() && input.operand().IsRegister()) {
      // Unblock this input so we can use it.
      blocked_.clear(
          compiler::AllocatedOperand::cast(input.operand()).GetRegister());
    }
    Register r = GetNextRegister(input_id, hint);
    pending = pending_register_
                  ->emplace(input.node()->id(),
                            PendingRegister{input.node(), r.code()})
                  .first;
    pending_register_reservation_->at(r.code()) = input_id;
    input.node()->SetHint(compiler::UnallocatedOperand(
        compiler::UnallocatedOperand::FIXED_REGISTER, r.code()));
  }

  auto representation = input.node()->GetMachineRepresentation();
  compiler::AllocatedOperand pending_input(compiler::AllocatedOperand::REGISTER,
                                           representation,
                                           pending->second.temp_reg);

  if (input.operand().IsUnallocated()) {
    auto this_operand = compiler::UnallocatedOperand::cast(input.operand());
    switch (this_operand.extended_policy()) {
      case compiler::UnallocatedOperand::NONE:
      case compiler::UnallocatedOperand::SAME_AS_INPUT:
        UNREACHABLE();

      case compiler::UnallocatedOperand::FIXED_REGISTER:
        input.SetAllocated(compiler::LocationOperand::REGISTER, representation,
                           this_operand.fixed_register_index());
        break;
      case compiler::UnallocatedOperand::MUST_HAVE_REGISTER:
      case compiler::UnallocatedOperand::REGISTER_OR_SLOT_OR_CONSTANT:
      case compiler::UnallocatedOperand::REGISTER_OR_SLOT:
        input.SetAllocated(pending_input);
        break;

      case compiler::UnallocatedOperand::FIXED_FP_REGISTER:
        UNREACHABLE();

      case compiler::UnallocatedOperand::MUST_HAVE_SLOT:
        UNREACHABLE();
    }
  }
  auto this_operand = compiler::AllocatedOperand::cast(input.operand());
  DCHECK(this_operand.IsRegister());
  if (this_operand.GetRegister() != pending_input.GetRegister()) {
    DCHECK(!node->Is<Phi>());
    pending_gaps_.AddMoveInputs(current_block_, current_pos_,
                                PendingGap::Fixed(pending_input, this_operand));
  }
  return pending;
}

void ExperimentalRegisterAllocator::NodeInputPrepass(NodeBase* node,
                                                     Input& input) {
  compiler::UnallocatedOperand operand =
      compiler::UnallocatedOperand::cast(input.operand());
  if (operand.basic_policy() == compiler::UnallocatedOperand::FIXED_SLOT) {
    UNREACHABLE();
  }
  switch (operand.extended_policy()) {
    case compiler::UnallocatedOperand::REGISTER_OR_SLOT: {
      if ((v8_flags.maglev_regalloc_stress & 4) == 0) {
        break;
      }
      // Stress mode: evict a random register by forcing that input...
      int num = v8_flags.maglev_regalloc_stress %
                pending_register_reservation_->size();
      NodeIdT node_in_reg = pending_register_reservation_->at(num);
      if (node_in_reg == kBlockedRegister || node_in_reg == kInvalidNodeId)
        break;
      input.SetUnallocated(compiler::UnallocatedOperand(
          compiler::UnallocatedOperand::FIXED_REGISTER,
          pending_register_->at(node_in_reg).temp_reg));
      [[fallthrough]];
    }
    case compiler::UnallocatedOperand::FIXED_REGISTER: {
      Register r = Register::from_code(operand.fixed_register_index());
      UnspillHere(r, input.node()->id());
      // Prevent register from being in prev. args used.
      blocked_.set(r);
      break;
    }
    default:
      break;
  }
}

void ExperimentalRegisterAllocator::NodeInput(NodeBase* node, Input& input) {
  if (input.operand().IsUnallocated()) {
    compiler::UnallocatedOperand operand =
        compiler::UnallocatedOperand::cast(input.operand());
    if (operand.basic_policy() == compiler::UnallocatedOperand::FIXED_SLOT) {
      UNREACHABLE();
    }
    if (operand.extended_policy() ==
        compiler::UnallocatedOperand::FIXED_REGISTER) {
      Register r = Register::from_code(operand.fixed_register_index());
      DCHECK_EQ(pending_register_reservation_->at(r.code()), kInvalidNodeId);
      DCHECK(blocked_.has(r));
    }
  }
  UpdatePendingRegister(node, input);
}

Register ExperimentalRegisterAllocator::GetNextRegister(
    NodeIdT id, std::list<Register> hints) {
  for (auto hint : hints) {
    if (pending_register_reservation_->at(hint.code()) == kInvalidNodeId &&
        !blocked_.has(hint)) {
      if (id == kInvalidNodeId) {
        blocked_.set(hint);
      } else {
        pending_register_reservation_->at(hint.code()) = id;
      }
      return hint;
    }
  }
  for (auto it = pending_register_reservation_->begin();
       it != pending_register_reservation_->end(); ++it) {
    if (id != kInvalidNodeId) DCHECK_NE(*it, id);
    auto reg = Register::from_code(it - pending_register_reservation_->begin());
    if (*it == kInvalidNodeId && !blocked_.has(reg)) {
      if (id == kInvalidNodeId) {
        blocked_.set(reg);
      } else {
        *it = id;
      }
      return reg;
    }
  }

  // TODO(olivf): Better heuristic what to spill.
  auto longest_it = pending_register_->end();
  bool found_constant = false;
  for (auto it = pending_register_->begin(); it != pending_register_->end();
       ++it) {
    // First choice: spill a constant.
    if (IsConstantNode(it->second.value->opcode())) {
      longest_it = it;
      found_constant = true;
    }
    if (!found_constant) {
      // Second choice: spill an already spilled value.
      if (it->second.value->result().operand().IsAllocated() &&
          it->second.value->is_loadable()) {
        longest_it = it;
      }
    }
    // Third choice: spill the value with the largest node id.
    if (longest_it == pending_register_->end()) {
      auto next = it;
      next++;
      if (next == pending_register_->end()) {
        longest_it = it;
      }
    }
  }
  DCHECK_NE(longest_it, pending_register_->end());

  Register spilled = Register::from_code(longest_it->second.temp_reg);
  UnspillHere(longest_it);
  return GetNextRegister(id, {spilled});
}

void ExperimentalRegisterAllocator::AllocateNodeToReg(ValueNode* node,
                                                      Register reg) {
  node->SetNoSpill();
  node->result().SetAllocated(ForceAllocate(reg, node, node));
  node->AddRegister(reg);
  DCHECK(node->result().operand().IsAllocated());
}

void ExperimentalRegisterAllocator::FixedSlotNode(ValueNode* node) {
  compiler::UnallocatedOperand operand =
      compiler::UnallocatedOperand::cast(node->result().operand());
  // Set the stack slot to exactly where the value is.
  compiler::AllocatedOperand location(compiler::AllocatedOperand::STACK_SLOT,
                                      node->GetMachineRepresentation(),
                                      operand.fixed_slot_index());
  node->result().SetAllocated(location);
  node->Spill(location);
}

void ExperimentalRegisterAllocator::SpillNode(ValueNode* node) {
  compiler::InstructionOperand location;
  MachineRepresentation rep = node->properties().is_tagged()
                                  ? MachineRepresentation::kTagged
                                  : MachineRepresentation::kWord32;

  auto SpillLocation = [&]() {
    if (node->properties().is_tagged()) {
      return compiler::AllocatedOperand(compiler::AllocatedOperand::STACK_SLOT,
                                        rep, next_free_slot_++);
    }
    return compiler::AllocatedOperand(compiler::AllocatedOperand::STACK_SLOT,
                                      rep, next_free_untagged_slot_++);
  };

  if (node->result().operand().IsAllocated()) {
    if (node->is_loadable()) return;
    // Spilling after we already allocated this node can happen if it ends up in
    // an eager deopt.
    DCHECK_IMPLIES(pending_register_, !pending_register_->count(node->id()));
    location = SpillLocation();
    node->Spill(compiler::AllocatedOperand::cast(location));
    return;
  }
  if (IsConstantNode(node->opcode())) {
    return;
  }

  compiler::UnallocatedOperand operand =
      compiler::UnallocatedOperand::cast(node->result().operand());
  if (operand.HasFixedSlotPolicy()) {
    return FixedSlotNode(node);
  }

  if (v8_flags.trace_maglev_regalloc_future) {
    std::cout << "~~ Spilling " << node->id() << "\n";
  }
  location = SpillLocation();

  node->Spill(compiler::AllocatedOperand::cast(location));

  if (operand.HasRegisterPolicy() || operand.HasFixedRegisterPolicy() ||
      operand.HasSameAsInputPolicy()) {
    auto pending = pending_register_->find(node->id());
    int reg;
    if (operand.HasFixedRegisterPolicy()) {
      reg = operand.fixed_register_index();
    } else if (pending != pending_register_->end()) {
      reg = pending->second.temp_reg;
    } else {
      auto hint = node->GetRegisterHint<Register>();
      if (hint == no_reg) {
        // TODO(olivf): We should randomize this...
        reg = (*AllocatableRegisters<Register>::kRegisters.rbegin()).code();
      } else {
        reg = hint.code();
      }
    }
    // TODO(olivf): This randomly blocks a reg... Not great.
    compiler::AllocatedOperand reg_location(
        compiler::AllocatedOperand::REGISTER, rep, reg);
    node->result().SetAllocated(reg_location);
    if (operand.HasSameAsInputPolicy()) {
      node->input(operand.input_index())
          .SetAllocated(
              compiler::AllocatedOperand(compiler::AllocatedOperand::REGISTER,
                                         node->input(operand.input_index())
                                             .node()
                                             ->GetMachineRepresentation(),
                                         reg));
    }
    return;
  }
  node->result().SetAllocated(compiler::AllocatedOperand::cast(location));
}

void ExperimentalRegisterAllocator::AllocateNode(ValueNode* node,
                                                 Register pending) {
  compiler::UnallocatedOperand operand =
      compiler::UnallocatedOperand::cast(node->result().operand());

  if (operand.basic_policy() == compiler::UnallocatedOperand::FIXED_SLOT) {
    DCHECK(node->Is<InitialValue>());
    DCHECK_IMPLIES(!graph_->is_osr(), operand.fixed_slot_index() < 0);
    FixedSlotNode(node);
    return;
  }

  switch (operand.extended_policy()) {
    case compiler::UnallocatedOperand::FIXED_REGISTER: {
      Register r = Register::from_code(operand.fixed_register_index());
      UnspillHere(r, node->id());
      AllocateNodeToReg(node, r);
      break;
    }

    case compiler::UnallocatedOperand::SAME_AS_INPUT: {
      if (pending == no_reg) pending = GetNextRegister(node->id(), {});
      AllocateNodeToReg(node, pending);
      auto result = compiler::AllocatedOperand::cast(node->result().operand());
      Input& input = node->input(operand.input_index());
      auto input_result = compiler::AllocatedOperand(
          result.location_kind(), input.node()->GetMachineRepresentation(),
          result.register_code());
      input.SetAllocated(input_result);
      break;
    }

    case compiler::UnallocatedOperand::REGISTER_OR_SLOT:
    case compiler::UnallocatedOperand::REGISTER_OR_SLOT_OR_CONSTANT:
    case compiler::UnallocatedOperand::MUST_HAVE_REGISTER: {
      if (pending == no_reg) pending = GetNextRegister(node->id(), {});
      AllocateNodeToReg(node, pending);
      break;
    }

    case compiler::UnallocatedOperand::FIXED_FP_REGISTER: {
      UNREACHABLE();
    }

    case compiler::UnallocatedOperand::NONE:
      DCHECK(IsConstantNode(node->opcode()));
      break;

    case compiler::UnallocatedOperand::MUST_HAVE_SLOT:
      UNREACHABLE();
  }
}

void ExperimentalRegisterAllocator::UnspillHere(Register reg, NodeIdT usage) {
  NodeIdT used = pending_register_reservation_->at(reg.code());
  if (used != kInvalidNodeId && used != kBlockedRegister && used != usage) {
    auto to_spill = pending_register_->find(used);
    DCHECK_NE(to_spill, pending_register_->end());
    UnspillHere(to_spill);
  }
}

void ExperimentalRegisterAllocator::UnspillHere(
    PendingRegisters::iterator pending) {
  if (auto gap = GenerateUnspill(pending->second)) {
    pending_gaps_.AddUnspill(current_block_, next_pos_, *gap);
  }
  DCHECK_EQ(pending_register_reservation_->at(pending->second.temp_reg),
            pending->second.value->id());
  pending_register_reservation_->at(pending->second.temp_reg) = kInvalidNodeId;
  pending_register_->erase(pending);
}

std::optional<ExperimentalRegisterAllocator::PendingGap>
ExperimentalRegisterAllocator::GenerateUnspill(PendingRegister& pending) {
  Register reg = Register::from_code(pending.temp_reg);
  CHECK_NE(reg, no_reg);
  ValueNode* value = pending.value;

  compiler::AllocatedOperand pending_reg(compiler::LocationOperand::REGISTER,
                                         value->GetMachineRepresentation(),
                                         reg.code());

  if (IsConstantNode(value->opcode())) {
    return PendingGap::Constant(value, pending_reg);
  }

  if (!value->result().operand().IsAllocated()) {
    SpillNode(value);
  }

  return PendingGap::Fixed(value->spill_slot(), pending_reg);
}

void ExperimentalRegisterAllocator::SpillAllPendingExcept(NodeBase* node,
                                                          bool need_restore) {
  if (!need_restore) {
    for (auto pending : *pending_register_) {
      if (pending.second.value != node) SpillNode(pending.second.value);
    }
    return;
  }

  while (!pending_register_->empty()) {
    auto it = pending_register_->begin();
    if (it->first == node->id()) {
      ++it;
      if (it == pending_register_->end()) break;
    }
    UnspillHere(it);
  }
}

void ExperimentalRegisterAllocator::SpillAllPending(BasicBlock* block) {
  for (auto& pending : *pending_register_) {
    if (auto gap = GenerateUnspill(pending.second)) {
      pending_gaps_.AddUnspill(block, block->control_node()->id(), *gap);
    }
    DCHECK_EQ(pending_register_reservation_->at(pending.second.temp_reg),
              pending.second.value->id());
    pending_register_reservation_->at(pending.second.temp_reg) = kInvalidNodeId;
  }

  pending_register_->clear();
}

void ExperimentalRegisterAllocator::Consts() {
  for (const auto& [ref, constant] : graph_->constants()) {
    constant->SetConstantLocation();
    USE(ref);
  }
  for (const auto& [index, constant] : graph_->root()) {
    constant->SetConstantLocation();
    USE(index);
  }
  for (const auto& [value, constant] : graph_->smi()) {
    constant->SetConstantLocation();
    USE(value);
  }
  for (const auto& [value, constant] : graph_->tagged_index()) {
    constant->SetConstantLocation();
    USE(value);
  }
  for (const auto& [value, constant] : graph_->int32()) {
    constant->SetConstantLocation();
    USE(value);
  }
  for (const auto& [value, constant] : graph_->uint32()) {
    constant->SetConstantLocation();
    USE(value);
  }
  for (const auto& [value, constant] : graph_->float64()) {
    constant->SetConstantLocation();
    USE(value);
  }
  for (const auto& [address, constant] : graph_->external_references()) {
    constant->SetConstantLocation();
    USE(address);
  }
  for (const auto& [ref, constant] : graph_->trusted_constants()) {
    constant->SetConstantLocation();
    USE(ref);
  }
}

void ExperimentalRegisterAllocator::AllocateLazyDeopt(
    const LazyDeoptInfo& deopt_info) {
  InputLocation* input = deopt_info.input_locations();
  deopt_info.ForEachInput([&](ValueNode* node) {
    DCHECK(!node->Is<Identity>());
    DCHECK(node->is_loadable());
    input->InjectLocation(node->loadable_slot());
    input++;
  });
}

void ExperimentalRegisterAllocator::AllocateEagerDeopt(Node* owner) {
  const EagerDeoptInfo* deopt_info = owner->eager_deopt_info();
  RegListBase<Register> clobbered;
  for (int i = 0; i < owner->input_count(); ++i) {
    Input& input = owner->input(i);
    auto alloc = compiler::AllocatedOperand::cast(input.operand());
    if (!alloc.IsRegister()) continue;
    clobbered.set(alloc.GetRegister());
  }
  InputLocation* input = deopt_info->input_locations();
  deopt_info->ForEachInput([&](ValueNode* node) {
    DCHECK(!node->Is<Identity>());
    // We might have dropped this node without spilling it. Spill it now.
    if (!node->has_register() && !node->is_loadable()) {
      SpillNode(node);
    } else if (!node->is_spilled() &&
               !(clobbered & node->result_registers<Register>()).is_empty()) {
      // Captured values in registers which are also used as inputs for this
      // instruction need to be preserved somehow.
      // TODO(olivf): Can/should we get rid of this restriction?
      SpillNode(node);
    }
    // TODO(olivf): Use node->result().operand() here. Needs some special
    // handling for constants.
    DCHECK(node->allocation().IsAllocated() || node->allocation().IsConstant());
    if (node->is_spilled()) {
      input->InjectLocation(node->spill_slot());
    } else {
      input->InjectLocation(node->allocation());
    }
    input++;
  });
}

void ExperimentalRegisterAllocator::ClobberReg(Register reg, NodeIdT val) {
  if (pending_register_reservation_->at(reg.code()) != val) {
    CHECK_EQ(pending_register_reservation_->at(reg.code()), kInvalidNodeId);
  }
}

void ExperimentalRegisterAllocator::Apply() {
  Consts();

  struct BBInfo {
    std::vector<NodeIdT> pending_register_reservation_merge_;
    PendingRegisters pending_register_merge_;
    void Merge(const BBInfo& other) {
      CHECK(other.initialized);
      if (!initialized) {
        initialized = true;
        pending_register_reservation_merge_ =
            other.pending_register_reservation_merge_;
        pending_register_merge_ = other.pending_register_merge_;
        return;
      }
      auto mine = pending_register_merge_.begin();
      auto their = other.pending_register_merge_.begin();
      while (their != other.pending_register_merge_.end()) {
        if (mine == pending_register_merge_.end()) {
          break;
        } else if (mine->first < their->first) {
          pending_register_reservation_merge_[mine->second.temp_reg] =
              kInvalidNodeId;
          mine = pending_register_merge_.erase(mine);
        } else if (their->first < mine->first) {
          ++mine;
        } else {
          ++mine;
          ++their;
        }
      }
    }
    bool seen = false;
    bool initialized = false;
  };

  std::vector<BBInfo> entry_status;
  entry_status.resize(graph_->max_block_id());

  std::set<BasicBlock*, ReverseBBId> todo;
  for (auto bb : graph_->exit_blocks()) {
    todo.insert(bb);
  }

  auto Apply = [&](NodeBase* node) {
    next_pos_ =
        node->Is<Phi>() ? current_block_->first_non_phi_id() : current_pos_;
    DCHECK_IMPLIES(node == current_block_->control_node(),
                   next_pos_ == kInvalidNodeId);
    current_pos_ = node->id();

    if (v8_flags.trace_maglev_regalloc_future) {
      DumpState();
      std::cout << "+ " << node->id() << " " << node->opcode();
    }

    if (node->properties().can_lazy_deopt()) {
      node->lazy_deopt_info()->ForEachInput(
          [&](ValueNode* node) { SpillNode(node); });
      SpillAllPendingExcept(node, node->properties().is_call());
    }
    if (auto value_node = node->TryCast<ValueNode>()) {
      bool is_allocated = value_node->result().operand().IsAllocated();
      auto pending = pending_register_->find(value_node->id());
      if (pending != pending_register_->end()) {
        PendingRegister copy = pending->second;
        pending_register_->erase(pending);
        pending_register_reservation_->at(copy.temp_reg) = kInvalidNodeId;
        if (!is_allocated) {
          AllocateNode(value_node, Register::from_code(copy.temp_reg));
        }
        auto result_operand =
            compiler::AllocatedOperand::cast(value_node->result().operand());
        if (!result_operand.IsRegister() ||
            result_operand.register_code() != copy.temp_reg) {
          auto pending_location = compiler::AllocatedOperand(
              compiler::AllocatedOperand::REGISTER,
              result_operand.representation(), copy.temp_reg);
          pending_gaps_.AddMovePrevious(
              current_block_, next_pos_,
              PendingGap::Fixed(result_operand, pending_location));
        }
      } else {
        if (!is_allocated) AllocateNode(value_node);
      }
      if (v8_flags.trace_maglev_regalloc_future) {
        std::cout << " (" << value_node->result().operand() << ")\n";
      }

      auto result_operand =
          compiler::AllocatedOperand::cast(value_node->result().operand());
      if (result_operand.IsRegister()) {
        Register reg = result_operand.GetRegister();
        if (pending_register_reservation_->at(reg.code()) != kInvalidNodeId) {
          if (v8_flags.trace_maglev_regalloc_future) {
            std::cout << "!!! For some reason this instuction wants " << reg
                      << " but it's used !!!";
          }
          UnspillHere(reg, node->id());
        }
        blocked_.set(reg);
      }
    } else {
      if (v8_flags.trace_maglev_regalloc_future) std::cout << "\n";
    }

    // This part of allocating the inputs is done only in the input blocks of
    // the respective input of the phi.
    if (!node->Is<Phi>()) {
      for (int i = 0; i < node->input_count(); ++i) {
        auto& input = node->input(i);
        if (input.operand().IsAllocated()) continue;
        if (v8_flags.maglev_regalloc_stress & (1L << (i + kStressModeBitsUsed)))
          SpillNode(input.node());
        NodeInputPrepass(node, input);
      }

      for (int i = 0; i < node->input_count(); ++i) {
        auto& input = node->input(i);
        NodeInput(node, input);
      }
    }
    {
      RegListBase<Register> temps;
      for (int i = 0; i < node->num_temporaries_needed<Register>(); ++i) {
        temps.set(GetNextRegister(kInvalidNodeId, {}));
      }
      node->assign_temporaries(temps);
      DCHECK_EQ(node->double_temporaries().Count(), 0);
      DCHECK_EQ(node->num_temporaries_needed<DoubleRegister>(), 0);
    }

    // Free temp regs
    blocked_ = RegListBase<Register>();
  };

  while (!todo.empty()) {
    current_pos_ = kInvalidNodeId;
    current_block_ = *todo.begin();
    if (v8_flags.trace_maglev_regalloc_future) {
      std::cout << "---- BB " << current_block_->id() << "\n";
    }
    todo.erase(todo.begin());
    if (entry_status[current_block_->id()].seen) continue;

    size_t suc_init = 0;
    current_block_->ForEachSuccessor([&](BasicBlock* suc) {
      if (entry_status[suc->id()].initialized) suc_init++;
    });
    if (suc_init != current_block_->successors().size()) {
      DCHECK_EQ(suc_init + 1, current_block_->successors().size());

      // We are missing a predecessor. This means we just entered a loop. Find
      // the header and start at the end of the loop.
      BasicBlock* loop = current_block_;
      while (!loop->is_loop()) {
        loop = loop->predecessor_at(0);
      }
      todo.insert(loop->backedge_predecessor());
      auto& loop_entry_state = entry_status[loop->id()];
      current_block_->ForEachSuccessor([&](BasicBlock* suc) {
        const BBInfo& suc_state = entry_status[suc->id()];
        if (suc_state.seen) loop_entry_state.Merge(suc_state);
      });

      // TODO(olivf): Add outer loop phis pending here?
      // Remove entries from the back-edge which are not live at loop entry.
      int reg = 0;
      for (auto id : loop_entry_state.pending_register_reservation_merge_) {
        if (id != kBlockedRegister && id >= loop->first_id()) {
          loop_entry_state.pending_register_merge_.erase(id);
          loop_entry_state.pending_register_reservation_merge_[reg] =
              kInvalidNodeId;
        }
        ++reg;
      }
      loop_entry_state.initialized = true;
      if (v8_flags.trace_maglev_regalloc_future) {
        std::cout << "[Initialized loop entry] b" << loop->id() << " ";
        DumpState(&loop_entry_state.pending_register_merge_);
      }
      continue;
    }

    DCHECK_EQ(current_block_->is_loop(),
              entry_status[current_block_->id()].initialized);
    BBInfo temp_bb_state_for_loops;
    BBInfo& bb_state = current_block_->is_loop()
                           ? temp_bb_state_for_loops
                           : entry_status[current_block_->id()];
    DCHECK(!bb_state.initialized);

    if (current_block_->successors().size() == 0) {
      bb_state.pending_register_reservation_merge_ =
          pending_register_reservation_initial_state_;
      bb_state.initialized = true;
    } else {
      current_block_->ForEachSuccessor([&](BasicBlock* suc) {
        const BBInfo& suc_state = entry_status[suc->id()];
        bb_state.Merge(suc_state);
      });
    }

    pending_register_ = &bb_state.pending_register_merge_;
    pending_register_reservation_ =
        &bb_state.pending_register_reservation_merge_;
    DCHECK_EQ(pending_register_reservation_->size(), max_reg_num_ + 1);

    auto ReconcilePendingRegistersFor = [&](BasicBlock* suc,
                                            BBInfo& other_state) {
      if (v8_flags.trace_maglev_regalloc_future) {
        std::cout << "b" << suc->id() << ": ";
      }
      int reg = 0;
      for (NodeIdT node : other_state.pending_register_reservation_merge_) {
        if (node != kBlockedRegister && node != kInvalidNodeId) {
          if (node != pending_register_reservation_->at(reg)) {
            PendingRegister& pending =
                other_state.pending_register_merge_.at(node);
            auto merged_pending = pending_register_->find(node);
            if (merged_pending == pending_register_->end()) {
              if (auto gap = GenerateUnspill(pending)) {
                if (v8_flags.trace_maglev_regalloc_future) {
                  std::cout << "v" << node << " ";
                  gap->Print();
                  std::cout << ", ";
                }
                pending_gaps_.AddUnspill(suc, suc->first_non_phi_id(), *gap);
              }
            } else {
              MachineRepresentation rep =
                  pending.value->GetMachineRepresentation();
              auto gap =
                  PendingGap::Fixed(compiler::AllocatedOperand(
                                        compiler::AllocatedOperand::REGISTER,
                                        rep, merged_pending->second.temp_reg),
                                    compiler::AllocatedOperand(
                                        compiler::AllocatedOperand::REGISTER,
                                        rep, pending.temp_reg));
              if (v8_flags.trace_maglev_regalloc_future) {
                std::cout << "v" << node << " ";
                gap.Print();
                std::cout << ",";
              }
              pending_gaps_.AddUnspill(suc, suc->first_non_phi_id(), gap);
            }
          }
        }
        reg++;
      }
      if (v8_flags.trace_maglev_regalloc_future) {
        std::cout << " / ";
      }
    };

    if (current_block_->successors().size() > 1) {
      if (v8_flags.trace_maglev_regalloc_future) {
        DumpState();
        std::cout << "[Mergin states] ";
      }
      current_block_->ForEachSuccessor([&](BasicBlock* suc) {
        BBInfo& other_state = entry_status[suc->id()];
        ReconcilePendingRegistersFor(suc, other_state);
      });
      if (v8_flags.trace_maglev_regalloc_future) {
        std::cout << "\n";
      }
    }

    Apply(current_block_->control_node());
    if (current_block_ == *graph_->begin()) {
      SpillAllPending(current_block_);
    }

    if (current_block_->successors().size() == 1) {
      BasicBlock* suc = current_block_->successors()[0];
      if (suc->has_phi()) {
        int pred_idx = 0;
        for (; pred_idx < suc->predecessor_count(); ++pred_idx) {
          if (suc->predecessor_at(pred_idx) == current_block_) break;
        }
        for (auto phi : *suc->phis()) {
          Input& phi_input = phi->input(pred_idx);
          UpdatePendingRegister(phi, phi_input);
        }
      }
    } else {
      current_block_->ForEachSuccessor(
          [&](BasicBlock* suc) { DCHECK(!suc->has_phi()); });
    }

    for (auto it = current_block_->nodes().rbegin();
         it != current_block_->nodes().rend(); ++it) {
      if (*it && (*it)->opcode() != Opcode::kIdentity &&
          !IsGapMoveNode((*it)->opcode())) {
        Apply(*it);
      }
    }
    if (current_block_->has_phi()) {
      for (auto phi : *current_block_->phis()) {
        Apply(phi);
      }
    }

    // TODO(olivf): If the pred is a controlflow split we should drop all
    // constants and spilled values here.

    current_block_->ForEachPredecessor([&](BasicBlock* pred) {
      const auto& pred_status = entry_status[pred->id()];
      // TODO(olivf): Only schedule once...
      bool is_loop_backedge = current_block_->is_loop() &&
                              current_block_->backedge_predecessor() == pred;
      if (is_loop_backedge) {
        DCHECK(pred_status.seen);
        return;
      }
      DCHECK(!pred_status.seen);
      todo.insert(pred);
    });

    // For loops the entry state exists already and we need to merge our current
    // state into it. For non-loops the bb_state is (reference) equal to the
    // entry state.
    if (current_block_->is_loop()) {
      DCHECK(entry_status[current_block_->id()].initialized);
      if (v8_flags.trace_maglev_regalloc_future) {
        std::cout << "[Merge loop entry] b" << current_block_->id() << " ";
      }
      DumpState(&entry_status[current_block_->id()].pending_register_merge_);
      entry_status[current_block_->id()].Merge(bb_state);
      DumpState(&entry_status[current_block_->id()].pending_register_merge_);
      pending_register_ =
          &entry_status[current_block_->id()].pending_register_merge_;
      pending_register_reservation_ = &entry_status[current_block_->id()]
                                           .pending_register_reservation_merge_;
      ReconcilePendingRegistersFor(current_block_, bb_state);
    }

    if (v8_flags.trace_maglev_regalloc_future) DumpState();
    pending_register_reservation_ = nullptr;
    pending_register_ = nullptr;
    entry_status[current_block_->id()].seen = true;
  }

  ResolveAllPendingGaps();

  // TODO(olivf): Fold this into some other pass.
  for (BasicBlock* bb : *graph_) {
    for (Node* node : bb->nodes()) {
      if (!node) continue;
      if (node->properties().can_eager_deopt()) {
        AllocateEagerDeopt(node);
      }
      if (node->properties().can_lazy_deopt()) {
        AllocateLazyDeopt(*node->lazy_deopt_info());
      }
    }
  }

  graph_->set_tagged_stack_slots(next_free_slot_);
  graph_->set_untagged_stack_slots(next_free_untagged_slot_);
}

void ExperimentalRegisterAllocator::ResolveAllPendingGaps() {
  // TODO(olivf): Instead of resolving gaps here, we should pass the
  // pending_gaps_ to the codegen!
  for (BasicBlock* cur : *graph_) {
    if (pending_gaps_.num(cur) == 0) continue;

    auto& pending = pending_gaps_.pending(cur);
    auto next_gap = pending.begin();
    auto old_size = cur->nodes().size();

    auto space_needed = pending_gaps_.num(cur);
    cur->nodes().resize(old_size + space_needed);

    auto read = cur->nodes().rbegin() + space_needed;
    auto write = cur->nodes().rbegin();

    auto WriteGaps = [&](NodeIdT pos) {
      if (next_gap->first == pos) {
        if (!next_gap->second.fixed_input_gaps_.empty()) {
          Node* load;
          if (next_gap->second.fixed_input_gaps_.size() == 1) {
            auto [source, target] = next_gap->second.fixed_input_gaps_.front();
            load = Node::New<GapMove>(graph_->zone(), 0, source, target);
          } else {
            load = Node::New<ParallelGapMove>(
                graph_->zone(), 0, next_gap->second.fixed_input_gaps_);
          }
          load->InitTemporaries();
          DCHECK_GT(space_needed, 0);
          space_needed--;
          *write++ = load;
        }
        for (auto gap : next_gap->second.constant_gaps_) {
          auto load = Node::New<ConstantGapMove>(graph_->zone(), 0, gap.first,
                                                 gap.second);
          load->InitTemporaries();
          DCHECK_GT(space_needed, 0);
          space_needed--;
          *write++ = load;
        }
        if (!next_gap->second.fixed_unspill_gaps_.empty()) {
          Node* load;
          if (next_gap->second.fixed_unspill_gaps_.size() == 1) {
            auto [source, target] =
                next_gap->second.fixed_unspill_gaps_.front();
            load = Node::New<GapMove>(graph_->zone(), 0, source, target);
          } else {
            load = Node::New<ParallelGapMove>(
                graph_->zone(), 0, next_gap->second.fixed_unspill_gaps_);
          }
          load->InitTemporaries();
          DCHECK_GT(space_needed, 0);
          space_needed--;
          *write++ = load;
        }
        for (auto gap : next_gap->second.fixed_gap_after_previous_) {
          auto [source, target] = gap;
          Node* load = Node::New<GapMove>(graph_->zone(), 0, source, target);
          load->InitTemporaries();
          DCHECK_GT(space_needed, 0);
          space_needed--;
          *write++ = load;
        }

        next_gap++;
      }
    };

    WriteGaps(cur->control_node()->id());
    while (read != write) {
      DCHECK_NE(next_gap, pending.end());
      DCHECK_LE(read, cur->nodes().rend());
      *write++ = *read;
      // TODO(olivf): We should also remove dead entries here.
      if (*read == nullptr) {
        read++;
        continue;
      }

      Node* node = *read;
      NodeIdT pos = node->id();
      WriteGaps(pos);
      read++;
    }
    DCHECK_EQ(space_needed, 0);
    DCHECK_EQ(next_gap, pending.end());
    DCHECK_LE(read, cur->nodes().rend());
  }
}

void ExperimentalRegisterAllocator::Verify() {
  static ValueNode* kClobbered = reinterpret_cast<ValueNode*>(-1);
  struct RegallocState {
    bool seen = false;
    std::vector<ValueNode*> registers;
    std::vector<ValueNode*> stack;
    std::vector<ValueNode*> untagged_stack;

    bool Merge(const RegallocState& other) {
      if (!seen) {
        *this = other;
        seen = true;
        return true;
      }
      bool changed = false;
      for (auto& content : {std::pair{&registers, &other.registers},
                            {&stack, &other.stack},
                            {&untagged_stack, &other.untagged_stack}}) {
        auto [target, source] = content;
        auto t = target->begin();
        auto s = source->begin();
        CHECK_EQ(target->size(), source->size());
        while (t != target->end()) {
          if (*t != *s && *t != kClobbered) {
            *t = kClobbered;
            changed = true;
          }
          t++;
          s++;
        }
      }
      return changed;
    }
  };

  std::vector<RegallocState> allocations;
  allocations.resize(graph_->max_block_id());

  std::set<BasicBlock*, ReverseBBId> todo;
  todo.insert(*graph_->begin());
  allocations[(*graph_->begin())->id()].registers.resize(max_reg_num_ + 1,
                                                         nullptr);
  allocations[(*graph_->begin())->id()].stack.resize(next_free_slot_, nullptr);
  allocations[(*graph_->begin())->id()].untagged_stack.resize(
      next_free_untagged_slot_, nullptr);
  std::vector<ValueNode*> args_stack;
  args_stack.resize(graph_->parameters().size() + 1 -
                        interpreter::Register::function_closure().index(),
                    nullptr);

  while (!todo.empty()) {
    BasicBlock* cur = *todo.begin();
    todo.erase(todo.begin());
    auto state = allocations[cur->id()];

    auto Update = [&](compiler::AllocatedOperand target,
                      ValueNode* value_node) {
      if (target.IsRegister()) {
        state.registers[target.register_code()] = value_node;
      } else if (target.IsStackSlot()) {
        if (target.index() < 0) {
          DCHECK_EQ(cur, *graph_->begin());
          DCHECK(value_node->is_tagged());
          args_stack[-target.index()] = value_node;
        } else if (value_node->is_tagged()) {
          state.stack[target.index()] = value_node;
        } else {
          state.untagged_stack[target.index()] = value_node;
        }
      } else {
        UNREACHABLE();
      }
    };
    auto Get = [&](compiler::AllocatedOperand source) -> ValueNode* {
      ValueNode* res = nullptr;
      if (source.IsRegister()) {
        res = state.registers[source.register_code()];
      } else if (source.IsStackSlot()) {
        if (source.representation() == MachineRepresentation::kTagged ||
            source.representation() == MachineRepresentation::kTaggedSigned ||
            source.representation() == MachineRepresentation::kTaggedPointer) {
          if (source.index() < 0) {
            res = args_stack[-source.index()];
          } else {
            res = state.stack[source.index()];
          }
        } else {
          res = state.untagged_stack[source.index()];
        }
      } else {
        UNREACHABLE();
      }
      // CHECK_NOT_NULL(res);
      // CHECK_NE(res, kClobbered);
      return res;
    };

    auto CheckInputs = [&](NodeBase* node) {
      for (int i = 0; i < node->input_count(); ++i) {
        ValueNode* in_value = node->input(i).node();
        auto in_operand =
            compiler::AllocatedOperand::cast(node->input(i).operand());
        ValueNode* actual_value = Get(in_operand);
        if (in_value != actual_value) {
          std::cout << "RegallocFail at v" << node->id() << " in b" << cur->id()
                    << "\n";
          std::cout << "The input " << i << " @ " << in_operand
                    << " which should contain " << in_value
                    << " actually contains " << actual_value << "\n";
          std::cout << "v" << in_value->id() << ": ";
          in_value->Print();
          std::cout << "v" << actual_value->id() << ": ";
          actual_value->Print();
          UNREACHABLE();
        }
      }
    };

    auto UpdateRegister = [&](NodeBase* node) {
      if (auto value_node = node->TryCast<ValueNode>()) {
        auto result =
            compiler::AllocatedOperand::cast(value_node->result().operand());
        Update(result, value_node);
        if (value_node->is_spilled()) {
          Update(value_node->spill_slot(), value_node);
        }
      } else if (auto gap = node->TryCast<GapMove>()) {
        Update(gap->target(), Get(gap->source()));
      } else if (auto parallel_gap = node->TryCast<ParallelGapMove>()) {
        std::list<ValueNode*> values;
        for (auto move : parallel_gap->moves()) {
          auto [source, _] = move;
          values.push_back(Get(source));
        }
        auto val = values.begin();
        for (auto move : parallel_gap->moves()) {
          auto [_, target] = move;
          Update(target, *val++);
        }
      } else if (auto cgap = node->TryCast<ConstantGapMove>()) {
        Update(cgap->target(), cgap->node());
      }
    };

    if (cur->has_phi()) {
      for (auto phi : *cur->phis()) {
        UpdateRegister(phi);
      }
    }

    for (auto node : cur->nodes()) {
      if (!node || node->opcode() == Opcode::kIdentity) continue;
      CheckInputs(node);
      UpdateRegister(node);
    }
    CheckInputs(cur->control_node());

    cur->ForEachSuccessor([&](BasicBlock* suc) {
      if (suc->has_phi()) {
        for (auto phi : *suc->phis()) {
          auto val = Get(compiler::AllocatedOperand::cast(
              phi->input(cur->predecessor_id()).operand()));
          CHECK_EQ(val, phi->input(cur->predecessor_id()).node());
        }
      }
      if (allocations[suc->id()].Merge(state)) {
        todo.insert(suc);
      }
    });
  }
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8
