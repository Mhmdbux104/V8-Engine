// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-regalloc-future.h"

#include <deque>
#include <sstream>
#include <type_traits>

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
    : graph_(graph) {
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

void ExperimentalRegisterAllocator::DumpState() {
  std::cout << "                  [ pend: ";
  for (auto p : pending_register_) {
    std::cout << p.first << "=" << Register::from_code(p.second.temp_reg)
              << ", ";
  }
  std::cout << "\n";
}

ExperimentalRegisterAllocator::PendingRegisters::iterator
ExperimentalRegisterAllocator::UpdatePendingRegister(NodeBase* node,
                                                     Input& input,
                                                     NodeIdT pos) {
  // TODO(olivf): If the input does not require a register and the input is
  // loadable and not in a register we should load it from there instead.

  NodeIdT input_id = input.node()->id();
  auto pending = pending_register_.find(input.node()->id());
  if (pending == pending_register_.end()) {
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
    Register r = GetNextRegister(input_id, hint, pos);
    pending = pending_register_
                  .emplace(input.node()->id(),
                           PendingRegister{input.node(), r.code()})
                  .first;
    pending_register_reservation_[r.code()] = input_id;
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
    pending_gaps_[pos].push_back(
        {GapPos::kBefore, PendingGap::Fixed(pending_input, this_operand)});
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
      static uint32_t do_stress = 0;
      if (++do_stress % 5 != 0) break;
      // Stress mode: evict a random register by forcing that input...
      input.SetUnallocated(compiler::UnallocatedOperand(
          compiler::UnallocatedOperand::FIXED_REGISTER,
          pending_register_.rbegin()->first));
      [[fallthrough]];
    }
    case compiler::UnallocatedOperand::FIXED_REGISTER: {
      Register r = Register::from_code(operand.fixed_register_index());
      SpillNow(r, input.node()->id(), node->id());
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
      DCHECK_EQ(pending_register_reservation_[r.code()], kInvalidNodeId);
      DCHECK(blocked_.has(r));
    }
  }
  UpdatePendingRegister(node, input, node->id());
}

Register ExperimentalRegisterAllocator::GetNextRegister(
    NodeIdT id, std::list<Register> hints, NodeIdT pos) {
  for (auto hint : hints) {
    if (pending_register_reservation_[hint.code()] == kInvalidNodeId &&
        !blocked_.has(hint)) {
      if (id == kInvalidNodeId) {
        blocked_.set(hint);
      } else {
        pending_register_reservation_[hint.code()] = id;
      }
      return hint;
    }
  }
  for (auto it = pending_register_reservation_.begin();
       it != pending_register_reservation_.end(); ++it) {
    if (id != kInvalidNodeId) DCHECK_NE(*it, id);
    auto reg = Register::from_code(it - pending_register_reservation_.begin());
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
  auto longest_it = pending_register_.end();
  bool found_constant = false;
  for (auto it = pending_register_.begin(); it != pending_register_.end();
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
    if (longest_it == pending_register_.end()) {
      auto next = it;
      next++;
      if (next == pending_register_.end()) {
        longest_it = it;
      }
    }
  }
  DCHECK_NE(longest_it, pending_register_.end());

  Register spilled = Register::from_code(longest_it->second.temp_reg);
  SpillNow(longest_it, pos);
  return GetNextRegister(id, {spilled}, pos);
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
    DCHECK(!pending_register_.count(node->id()));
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
    auto pending = pending_register_.find(node->id());
    int reg;
    if (operand.HasFixedRegisterPolicy()) {
      reg = operand.fixed_register_index();
    } else if (pending != pending_register_.end()) {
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
      SpillNow(r, node->id(), node->id());
      AllocateNodeToReg(node, r);
      break;
    }

    case compiler::UnallocatedOperand::SAME_AS_INPUT: {
      if (pending == no_reg)
        pending = GetNextRegister(node->id(), {}, node->id());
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
      if (pending == no_reg)
        pending = GetNextRegister(node->id(), {}, node->id());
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

void ExperimentalRegisterAllocator::SpillNow(Register reg, NodeIdT usage,
                                             NodeIdT pos) {
  NodeIdT used = pending_register_reservation_[reg.code()];
  if (used != kInvalidNodeId && used != kBlockedRegister && used != usage) {
    auto to_spill = pending_register_.find(used);
    DCHECK_NE(to_spill, pending_register_.end());
    SpillNow(to_spill, pos);
  }
}

void ExperimentalRegisterAllocator::SpillNow(PendingRegisters::iterator pending,
                                             NodeIdT at) {
  if (auto gap = SpillNow(pending->second)) {
    pending_gaps_[at].push_back({GapPos::kAfter, *gap});
  }
  pending_register_reservation_[pending->second.temp_reg] = kInvalidNodeId;
  pending_register_.erase(pending);
}

Node* ExperimentalRegisterAllocator::PendingGapToGap(PendingGap pending,
                                                     Node* node) {
  switch (pending.kind) {
    case PendingGap::kFixed: {
      auto load = Node::New<GapMove>(graph_->zone(), 0, pending.source_operand,
                                     pending.target);
      load->InitTemporaries();
      return load;
    }
    case PendingGap::kConstant: {
      auto load = Node::New<ConstantGapMove>(graph_->zone(), 0,
                                             pending.constant, pending.target);
      load->InitTemporaries();
      return load;
    }
  }
}

std::optional<ExperimentalRegisterAllocator::PendingGap>
ExperimentalRegisterAllocator::SpillNow(PendingRegister& pending) {
  Register reg = Register::from_code(pending.temp_reg);
  CHECK_NE(reg, no_reg);
  DCHECK_EQ(pending_register_reservation_[pending.temp_reg],
            pending.value->id());
  pending_register_reservation_[pending.temp_reg] = kInvalidNodeId;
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

void ExperimentalRegisterAllocator::SpillAllPending(NodeIdT pos,
                                                    bool need_restore) {
  if (!need_restore) {
    for (auto pending : pending_register_) {
      SpillNode(pending.second.value);
    }
    return;
  }

  while (!pending_register_.empty()) {
    auto it = pending_register_.begin();
    if (it->first == pos) {
      ++it;
      if (it == pending_register_.end()) break;
    }
    SpillNow(it, pos);
  }
}

void ExperimentalRegisterAllocator::SpillAllPending(BasicBlock* block) {
  for (auto& pending : pending_register_) {
    if (auto gap = SpillNow(pending.second)) {
      block->nodes().push_back(PendingGapToGap(*gap));
    }
  }
  pending_register_.clear();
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
  if (pending_register_reservation_[reg.code()] != val) {
    CHECK_EQ(pending_register_reservation_[reg.code()], kInvalidNodeId);
  }
}

void ExperimentalRegisterAllocator::Apply() {
  Consts();

  struct BBInfo {
    std::vector<NodeIdT> pending_register_reservation_merge_;
    PendingRegisters pending_register_merge_;
    std::vector<NodeIdT> merge(
        const std::vector<NodeIdT>& pending_register_reservation,
        const PendingRegisters& pending_register, bool is_loop_backedge) {
      std::vector<NodeIdT> needs_spilling;
      auto out = pending_register_merge_.begin();
      if (out == pending_register_merge_.end()) {
        DCHECK(!is_loop_backedge);
        pending_register_reservation_merge_ = pending_register_reservation;
        pending_register_merge_ = pending_register;
        merges = 1;
        return {};
      }
      merges++;
      auto in = pending_register.begin();
      while (in != pending_register.end()) {
        if (out == pending_register_merge_.end() || in->first < out->first) {
          if (!is_loop_backedge &&
              pending_register_reservation_merge_[in->second.temp_reg] ==
                  kInvalidNodeId) {
            out = pending_register_merge_.emplace(in->first, in->second).first;
            pending_register_reservation_merge_[in->second.temp_reg] =
                in->first;
          } else {
            if (v8_flags.trace_maglev_regalloc_future) {
              std::cout << "!!! spilling v" << out->second.value->id()
                        << " because the pending register "
                        << Register::from_code(in->second.temp_reg)
                        << " is already used in another branch !!!\n";
            }
            needs_spilling.push_back(in->first);
          }
          ++in;
        } else if (out->first < in->first) {
          // TODO(olivf): Should we spill these too? But then we need to know
          // into which blocks...
          DCHECK(!is_loop_backedge);
          ++out;
        } else {
          // TODO(olivf): Reconcile register and rest of details...
          if (out->second.temp_reg != in->second.temp_reg) {
            if (v8_flags.trace_maglev_regalloc_future) {
              std::cout << "!!! spilling v" << out->second.value->id()
                        << " because two branches have different "
                           "alloc "
                        << Register::from_code(out->second.temp_reg) << " vs. "
                        << Register::from_code(in->second.temp_reg) << " !!!\n";
            }
            needs_spilling.push_back(in->first);
          } else if (!is_loop_backedge) {
            DCHECK_EQ(out->second.value, in->second.value);
          }
          ++in;
          ++out;
        }
      }
      return needs_spilling;
    }
    bool seen = false;
    uint32_t merges = 0;
  };

  std::vector<BBInfo> status;
  status.resize(graph_->max_block_id());

  std::set<BasicBlock*, ReverseBBId> todo;
  for (auto bb : graph_->exit_blocks()) {
    todo.insert(bb);
    status[bb->id()].pending_register_reservation_merge_ =
        pending_register_reservation_initial_state_;
  }

  auto Apply = [&](NodeBase* node) {
    if (v8_flags.trace_maglev_regalloc_future) {
      DumpState();
      std::cout << "+ " << node->id() << " " << node->opcode();
    }

    if (node->properties().can_lazy_deopt()) {
      node->lazy_deopt_info()->ForEachInput(
          [&](ValueNode* node) { SpillNode(node); });
      SpillAllPending(node->id(), node->properties().is_call());
    }
    if (auto value_node = node->TryCast<ValueNode>()) {
      bool is_allocated = value_node->result().operand().IsAllocated();
      auto pending = pending_register_.find(value_node->id());
      if (pending != pending_register_.end()) {
        PendingRegister copy = pending->second;
        pending_register_.erase(pending);
        pending_register_reservation_[copy.temp_reg] = kInvalidNodeId;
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
          pending_gaps_[node->id()].push_back(
              {GapPos::kAfter,
               PendingGap::Fixed(result_operand, pending_location)});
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
        if (pending_register_reservation_[reg.code()] != kInvalidNodeId) {
          if (v8_flags.trace_maglev_regalloc_future) {
            std::cout << "!!! For some reason this instuction wants " << reg
                      << " but it's used !!!";
          }
          SpillNow(reg, node->id(), node->id());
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
        temps.set(GetNextRegister(kInvalidNodeId, {}, node->id()));
      }
      node->assign_temporaries(temps);
      DCHECK_EQ(node->double_temporaries().Count(), 0);
      DCHECK_EQ(node->num_temporaries_needed<DoubleRegister>(), 0);
    }
    // Free temp regs
    blocked_ = RegListBase<Register>();
  };

  while (!todo.empty()) {
    BasicBlock* cur = *todo.begin();
    if (v8_flags.trace_maglev_regalloc_future) {
      std::cout << "---- BB " << cur->id() << "\n";
    }
    todo.erase(todo.begin());
    auto& bb_status = status[cur->id()];
    if (bb_status.seen) continue;
    DCHECK_LE(bb_status.merges, cur->successors().size());

    bool end_of_loop = cur->successors().size() == 1 &&
                       cur->successors()[0]->is_loop() &&
                       cur->successors()[0]->backedge_predecessor() == cur;
    if (bb_status.merges < cur->successors().size() && !end_of_loop) {
      // We are missing a predecessor. This means we just entered a loop. Find
      // the header and start at the end of the loop.
      BasicBlock* loop = cur;
      while (!loop->is_loop()) {
        loop = loop->predecessor_at(0);
      }
      todo.insert(loop->backedge_predecessor());
      auto& loop_end_state = status[loop->backedge_predecessor()->id()];
      loop_end_state.pending_register_merge_ =
          bb_status.pending_register_merge_;
      loop_end_state.pending_register_reservation_merge_ =
          bb_status.pending_register_reservation_merge_;
      continue;
    }
    bb_status.seen = true;
    pending_register_ = bb_status.pending_register_merge_;
    pending_register_reservation_ =
        bb_status.pending_register_reservation_merge_;
    DCHECK_EQ(pending_register_reservation_.size(), max_reg_num_ + 1);

    Apply(cur->control_node());
    if (cur == *graph_->begin()) {
      SpillAllPending(cur);
    }

    if (cur->successors().size() == 1) {
      BasicBlock* suc = cur->successors()[0];
      if (suc->has_phi()) {
        int pred_idx = 0;
        for (; pred_idx < suc->predecessor_count(); ++pred_idx) {
          if (suc->predecessor_at(pred_idx) == cur) break;
        }
        for (auto phi : *suc->phis()) {
          Input& phi_input = phi->input(pred_idx);
          UpdatePendingRegister(phi, phi_input, cur->control_node()->id());
        }
      }
    } else {
      cur->ForEachSuccessor([&](BasicBlock* suc) { DCHECK(!suc->has_phi()); });
    }

    for (auto it = cur->nodes().rbegin(); it != cur->nodes().rend(); ++it) {
      if (*it && (*it)->opcode() != Opcode::kIdentity &&
          (*it)->opcode() != Opcode::kGapMove &&
          (*it)->opcode() != Opcode::kConstantGapMove) {
        Apply(*it);
      }
    }
    if (cur->has_phi()) {
      for (auto phi : *cur->phis()) {
        Apply(phi);
      }
    }

    if (v8_flags.trace_maglev_regalloc_future) DumpState();

    // TODO(olivf): If the pred is a controlflow split we should drop all
    // constants and spilled values here.

    cur->ForEachPredecessor([&](BasicBlock* pred) {
      auto& pred_status = status[pred->id()];
      // TODO(olivf): Only schedule once...
      bool is_loop_backedge =
          cur->is_loop() && cur->backedge_predecessor() == pred;
      auto needs_spilling = pred_status.merge(
          pending_register_reservation_, pending_register_, is_loop_backedge);
      for (auto id : needs_spilling) {
        if (auto gap = SpillNow(pending_register_.at(id))) {
          cur->nodes().insert(cur->nodes().begin(), 1, PendingGapToGap(*gap));
        }
        pending_register_.erase(id);
      }
      if (is_loop_backedge) {
        DCHECK(pred_status.seen);
        return;
      }
      DCHECK(!pred_status.seen);
      todo.insert(pred);
    });
  }

  for (BasicBlock* cur : *graph_) {
    if (cur->has_phi()) {
      for (auto phi : *cur->phis()) {
        auto pending_it = pending_gaps_.find(phi->id());
        if (pending_it != pending_gaps_.end()) {
          for (auto pending : pending_it->second) {
            auto [pos, gap] = pending;
            if (pos != GapPos::kAfter) {
              std::cout << "Requested gap is supposed to move ";
              gap.Print();
              std::cout << " at v" << phi->id() << "\n";
            }
            DCHECK_EQ(pos, GapPos::kAfter);
            cur->nodes().insert(cur->nodes().begin(), 1, PendingGapToGap(gap));
          }
        }
      }
    }
    auto it = cur->nodes().begin();
    for (; it != cur->nodes().end();) {
      if (*it && (*it)->opcode() != Opcode::kIdentity &&
          (*it)->opcode() != Opcode::kGapMove &&
          (*it)->opcode() != Opcode::kConstantGapMove) {
        auto node = *it;
        if (node->properties().can_eager_deopt()) {
          AllocateEagerDeopt(node);
        }
        if (node->properties().can_lazy_deopt()) {
          AllocateLazyDeopt(*node->lazy_deopt_info());
        }
        ResolveGaps(cur, it, node);
      } else {
        ++it;
      }
    }
    ResolveGaps(cur, it, cur->control_node());
  }

  graph_->set_tagged_stack_slots(next_free_slot_);
  graph_->set_untagged_stack_slots(next_free_untagged_slot_);
}

void ExperimentalRegisterAllocator::ResolveGaps(
    BasicBlock* block, BasicBlock::Nodes::iterator& pos, NodeBase* node) {
  auto pending_it = pending_gaps_.find(node->id());
  if (pending_it != pending_gaps_.end()) {
    std::list<Node*> before;
    std::list<Node*> after;

    Node* instr = pos != block->nodes().end() ? *pos : nullptr;
    int i = 1;
    for (auto pending_gap : pending_it->second) {
      auto [gap_pos, pending] = pending_gap;
      Node* gap_node = PendingGapToGap(pending, instr);
      gap_node->set_id(node->id() * 100 + i++);
      std::list<Node*>* target;
      switch (gap_pos) {
        case GapPos::kBefore:
          target = &before;
          break;
        case GapPos::kAfter:
          target = &after;
          break;
      }
      switch (pending.kind) {
        case PendingGap::kConstant:
          target->push_back(gap_node);
          break;
        default:
          target->push_front(gap_node);
          break;
      }
    }
    DCHECK_NE(0, before.size() + after.size());
    pos = block->nodes().insert(pos, before.size() + after.size(), nullptr);
    pos = std::copy(before.begin(), before.end(), pos);
    if (instr) {
      *(pos++) = instr;
    }
    pos = std::copy(after.begin(), after.end(), pos);
  } else {
    if (block->nodes().end() != pos) ++pos;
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
