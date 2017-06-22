// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/wasm-baseline.h"

#include "src/assembler.h"
#include "src/wasm/wasm-opcodes.h"

using namespace v8::internal;
using namespace v8::internal::compiler;
using namespace v8::internal::wasm;

namespace {
constexpr bool spill_all_locals_on_block_entry = false;
constexpr bool spill_always = false;
}

#define __ masm_.

WasmBaselineCompiler::WasmBaselineCompiler(Isolate* isolate)
    : masm_(isolate, nullptr, 0, CodeObjectRequired::kYes) {}

void WasmBaselineCompiler::StartFunction(Vector<ValueType> locals,
                                         uint32_t stack_space) {
  DCHECK_EQ(0, locals_.size());
  locals_.assign(locals.begin(), locals.end());
  DCHECK_EQ(0, blocks_.size());
  blocks_.emplace_back();
  auto& block = blocks_.back();
  __ EnterFrame(StackFrame::WASM_COMPILED);
  stack_space += 8* locals.size();
  if (stack_space) {
    __ subl(rsp, Immediate(stack_space));
  }
  for (ValueType type : locals) {
    switch (type) {
      case kWasmI32:
        block.stack_state.emplace_back(0);
        break;
      default:
        UNIMPLEMENTED();
    }
    if (spill_always) Spill(block.stack_height() - 1);
  }
}

void WasmBaselineCompiler::EndFunction() {
  DCHECK_EQ(1, blocks_.size());
  blocks_.pop_back();
  // TODO(clemensh): Check if return was called, otherwise leave frame.
}

void WasmBaselineCompiler::I32Const(uint32_t value) {
  blocks_.back().stack_state.emplace_back(value);
  if (spill_always) Spill(blocks_.back().stack_height() - 1);
}

Register WasmBaselineCompiler::GetBinaryOpTargetRegister(ValueType type) {
  auto& block = blocks_.back();
  auto &slot_lhs = block.stack_state[block.stack_state.size() - 2];
  auto &slot_rhs = block.stack_state[block.stack_state.size() - 1];
  if (slot_lhs.loc == StackSlot::kRegister && GetNumUses(slot_lhs.reg) == 1) {
    return slot_lhs.reg;
  }
  if (slot_rhs.loc == StackSlot::kRegister && GetNumUses(slot_rhs.reg) == 1) {
    return  slot_rhs.reg;
  }
  return GetUnusedRegister(type);
}

void WasmBaselineCompiler::I32Add() {
  TempRegister target_reg(this, GetBinaryOpTargetRegister(kWasmI32));
  auto& block = blocks_.back();
  if (block.stack_state.back().loc == StackSlot::kConstant) {
    int32_t value = block.stack_state.back().i32_const;
    block.stack_state.pop_back();
    TempRegister lhs = PopToRegister(kWasmI32);
    if (lhs.reg().code() == target_reg.reg().code()) {
      __ addl(lhs.reg(), Immediate(value));
      PushRegister(std::move(target_reg));
      return;
    } else {
      __ leal(target_reg.reg(), Operand(lhs.reg(), value));
      PushRegister(std::move(target_reg));
      return;
    }
  }
  TempRegister rhs = PopToRegister(kWasmI32);
  TempRegister lhs = PopToRegister(kWasmI32);
  emit_i32_add(target_reg.reg(), lhs.reg(), rhs.reg());
  PushRegister(std::move(target_reg));
}

void WasmBaselineCompiler::I32Sub() {
  TempRegister target_reg(this, GetBinaryOpTargetRegister(kWasmI32));
  auto& block = blocks_.back();
  if (block.stack_state.back().loc == StackSlot::kConstant) {
    uint32_t value = block.stack_state.back().i32_const;
    block.stack_state.pop_back();
    TempRegister lhs = PopToRegister(kWasmI32);
    if (lhs.reg().code() == target_reg.reg().code()) {
      __ subl(lhs.reg(), Immediate(value));
      PushRegister(std::move(target_reg));
      return;
    } else if (value <= kMaxInt) {
      __ leal(target_reg.reg(), Operand(lhs.reg(), -value));
      PushRegister(std::move(target_reg));
      return;
    }
  }
  TempRegister rhs = PopToRegister(kWasmI32);
  TempRegister lhs = PopToRegister(kWasmI32);
  emit_i32_sub(target_reg.reg(), lhs.reg(), rhs.reg());
  PushRegister(std::move(target_reg));
}

void WasmBaselineCompiler::StartBlock(bool is_loop,
                                      Vector<ValueType> types) {
  if (spill_all_locals_on_block_entry) {
    SpillLocals();
  } else {
    EnsureLocalsInRegisters();
  }

  for (ValueType t : types) {
    PushRegister(GetUnusedRegister(t));
  }
  blocks_.emplace_back();
  auto &block = blocks_.back();
  block.InitFrom(blocks_[blocks_.size() - 2]);
  uint32_t arity = static_cast<uint32_t>(types.size());
  block.exit_arity = arity;
  if (is_loop) {
    __ bind(&block.label);
  } else {
    block.label_arity = arity;
  }
}

void WasmBaselineCompiler::EndBlock() {
  TransferLocals(blocks_[blocks_.size() - 2]);
  Label* label = &blocks_.back().label;
  if (!label->is_bound()) __ bind(label);
  blocks_.pop_back();
}

void WasmBaselineCompiler::Br(uint32_t depth) { DoControlTransfer(depth); }

void WasmBaselineCompiler::BrIf(uint32_t depth) {
  Label no_break;
  auto &block = blocks_.back();
  auto &slot = block.stack_state.back();
  switch (slot.loc) {
    case StackSlot::kRegister:
      __ testl(slot.reg, slot.reg);
      break;
    case StackSlot::kConstant:
      // TODO(clemensh): No need to emit any code here.
      if (!slot.i32_const) __ jmp(&no_break);
      break;
    case StackSlot::kStack:
      __ cmpl(Operand(rbp, -8 - 8 * (block.stack_height() - 1)), Immediate(0));
      break;
  }
  __ j(zero, &no_break);

  DoControlTransfer(depth);
  __ bind(&no_break);
}

void WasmBaselineCompiler::Return(ValueType type) {
  DCHECK_EQ(kWasmI32, type);
  TempRegister reg = PopToRegister(kWasmI32);
  if (reg.reg().code() != rax.code()) __ movl(rax, reg.reg());
  __ LeaveFrame(StackFrame::WASM_COMPILED);
  __ Ret();
}

void WasmBaselineCompiler::GetLocal(uint32_t index) {
  DCHECK_GT(locals_.size(), index);
  auto &block = blocks_.back();
  StackSlot& slot = block.stack_state[index];
  switch (slot.loc) {
    case StackSlot::kRegister:
      PushRegister(slot.reg);
      break;
    case StackSlot::kConstant:
      blocks_.back().stack_state.emplace_back(slot.i32_const);
      break;
    case StackSlot::kStack: {
      Register reg = GetUnusedRegister(locals_[index]);
      Fill(reg, index);
      PushRegister(reg);
    } break;
  }
  if (spill_always) Spill(block.stack_height() - 1);
}

void WasmBaselineCompiler::SetLocal(uint32_t index) {
  DCHECK_GT(locals_.size(), index);
  auto& block = blocks_.back();
  StackSlot& source_slot = block.stack_state.back();
  StackSlot& target_slot = block.stack_state[index];
  switch (source_slot.loc) {
    case StackSlot::kRegister:
    case StackSlot::kConstant:
      DropStackSlot(index);
      target_slot = source_slot;
      break;
    case StackSlot::kStack:
      switch (target_slot.loc) {
        case StackSlot::kRegister:
          Fill(target_slot.reg, block.stack_height() - 1);
          break;
        case StackSlot::kConstant:
        case StackSlot::kStack: {
          Register target_reg = GetUnusedRegister(locals_[index]);
          Fill(target_reg, block.stack_height() - 1);
          target_slot.loc = StackSlot::kRegister;
          target_slot.reg = target_reg;
          block.inc_used(target_reg);
        } break;
      }
      break;
  }
  block.stack_state.pop_back();
  if (spill_always) SpillLocals();
}

void WasmBaselineCompiler::DoControlTransfer(uint32_t depth) {
  DCHECK_GT(blocks_.size(), depth);
  if (depth < blocks_.size() - 1) {
    TransferLocals(blocks_[blocks_.size() - 2 - depth]);
  }
  auto& target = blocks_[blocks_.size() - 1 - depth];
  __ jmp(&target.label);
  // Before: -------------------|----- pop_count -----|-- arity --|
  //                            ^target_stack_height  ^stack_base ^stack_height
  // After:  -------|-- arity --|
  //                ^           ^target_stack_height
  //                ^target_stack_base
  uint32_t stack_height = current_stack_height();
  uint32_t arity = target.label_arity;
  uint32_t target_stack_height = target.stack_height();
  uint32_t stack_base = stack_height - arity;
  uint32_t target_stack_base = target_stack_height - arity;
  // uint32_t pop_count = stack_height - target_stack_height;
  for (uint32_t i = target_stack_base; i < stack_base; ++i) {
    DropStackSlot(i);
  }
  for (uint32_t i = 0; i < arity; ++i) {
    TransferStackSlot(target, target_stack_base + i, blocks_.back(),
                      stack_base + i);
  }
}

void WasmBaselineCompiler::DropStackSlot(uint32_t index) {
  auto& block = blocks_.back();
  auto& slot = block.stack_state[index];
  // The only loc we care about is register. Other types don't occupy anything.
  if (slot.loc != StackSlot::kRegister) return;
  // Free the register, then set the loc to "stack".
  // No need to write back, the value should be dropped.
  block.dec_used(slot.reg);
  slot.loc = StackSlot::kStack;
}

void WasmBaselineCompiler::TransferStackSlot(const BlockState& target,
                                             uint32_t target_index,
                                             const BlockState& source,
                                             uint32_t source_index) {
  auto& target_slot = target.stack_state[target_index];
  auto& source_slot = source.stack_state[source_index];
  switch (target_slot.loc) {
    case StackSlot::kConstant:
      UNREACHABLE();
      break;
    case StackSlot::kRegister: {
      Register target_reg = target_slot.reg;
      switch (source_slot.loc) {
        case StackSlot::kConstant:
          // TODO(clemensh): Handle other types than i32.
          __ movl(target_reg, Immediate(source_slot.i32_const));
          break;
        case StackSlot::kRegister: {
          Register source_reg = source_slot.reg;
          if (source_reg.is(target_reg)) return;
          if (source.is_used(target_reg)) {
            // TODO(clemensh): Free this register somehow.
            UNIMPLEMENTED();
          }
          __ movl(target_reg, source_reg);
        } break;
        case StackSlot::kStack:
          Fill(target_reg, source_index);
          break;
      }
    } break;
    case StackSlot::kStack:
      switch (source_slot.loc) {
        case StackSlot::kConstant:
          // TODO(clemensh): Handle other types than i32.
          Spill(target_index, Immediate(source_slot.i32_const));
          break;
        case StackSlot::kRegister:
          Spill(target_index, source_slot.reg);
          break;
        case StackSlot::kStack: {
          // TODO(clemensh): Implement other types than i32.
          Register reg = GetUnusedRegister(kWasmI32);
          Fill(reg, source_index);
          Spill(target_index, reg);
        } break;
      }
  }
}

void WasmBaselineCompiler::TransferLocals(const BlockState& target) {
  uint32_t num_locals = static_cast<uint32_t>(locals_.size());
  BlockState& block = blocks_.back();
  DCHECK_NE(&block, &target);
  for (uint32_t i = 0; i < num_locals; ++i) {
    auto& source_slot = block.stack_state[i];
    auto& target_slot = target.stack_state[i];
    switch (target_slot.loc) {
      case StackSlot::kConstant:
        UNREACHABLE();
      case StackSlot::kRegister:
        switch (source_slot.loc) {
          case StackSlot::kConstant:
            LoadConstant(target_slot.reg, WasmValue(source_slot.i32_const));
            break;
          case StackSlot::kRegister:
            // TODO(clemensh): Other types.
            if (target_slot.reg.code() != source_slot.reg.code()) {
              __ movl(target_slot.reg, source_slot.reg);
            }
            break;
          case StackSlot::kStack:
            Fill(target_slot.reg, i);
            break;
        }
        break;
      case StackSlot::kStack:
        Spill(i);
        break;
    }
  }
}

void WasmBaselineCompiler::Fill(Register reg, uint32_t index) {
  // TODO(clemensh): Handle different types here.
  __ movl(reg, Operand(rbp, -8 - 8 * index));
}

void WasmBaselineCompiler::Spill(uint32_t index) {
  auto& block = blocks_.back();
  auto& slot = block.stack_state[index];
  switch (slot.loc) {
    case StackSlot::kRegister:
      Spill(index, slot.reg);
      block.dec_used(slot.reg);
      break;
    case StackSlot::kConstant:
      Spill(index, Immediate(slot.i32_const));
      break;
    case StackSlot::kStack:
      return;
  }
  slot.loc = StackSlot::kStack;
}

void WasmBaselineCompiler::Spill(uint32_t index, Register reg) {
  // TODO(clemensh): Handle different types here.
  __ movl(Operand(rbp, -8 - 8 * index), reg);
}

void WasmBaselineCompiler::Spill(uint32_t index, Immediate imm) {
  // TODO(clemensh): Handle different types here.
  __ movl(Operand(rbp, -8 - 8 * index), imm);
}

void WasmBaselineCompiler::SpillLocals() {
  uint32_t num_locals = static_cast<uint32_t>(locals_.size());
  for (uint32_t i = 0; i < num_locals; ++i) {
    Spill(i);
  }
}

void WasmBaselineCompiler::EnsureLocalsInRegisters() {
  uint32_t num_locals = static_cast<uint32_t>(locals_.size());
  auto& block = blocks_.back();
  for (uint32_t i = 0; i < num_locals; ++i) {
    auto& slot = block.stack_state[i];
    switch (slot.loc) {
      case StackSlot::kRegister:
        break;
      case StackSlot::kConstant: {
        Register reg = GetUnusedRegister(locals_[i]);
        LoadConstant(reg, WasmValue(slot.i32_const));
        slot.loc = StackSlot::kRegister;
        slot.reg = reg;
        block.inc_used(reg);
      } break;
      case StackSlot::kStack:
        UNIMPLEMENTED();
        break;
    }
  }
}

WasmBaselineCompiler::TempRegister WasmBaselineCompiler::PopToRegister(
    ValueType type) {
  auto &block = blocks_.back();
  StackSlot slot = block.stack_state.back();
  block.stack_state.pop_back();
  switch (slot.loc) {
    case StackSlot::kRegister:
      return TempRegister(this, slot.reg, true);
    case StackSlot::kConstant: {
      Register reg = GetUnusedRegister(type);
      LoadConstant(reg, WasmValue(slot.i32_const));
      return TempRegister(this, reg);
    }
    case StackSlot::kStack: {
      Register reg = GetUnusedRegister(type);
      Fill(reg, block.stack_height());
      return TempRegister(this, reg);
    }
  }
  UNREACHABLE();
}

void WasmBaselineCompiler::DropTopOfStack() {
  auto& block = blocks_.back();
  DropStackSlot(static_cast<uint32_t>(block.stack_state.size()) - 1);
  block.stack_state.pop_back();
}

void WasmBaselineCompiler::PushRegister(Register reg) {
  auto &block = blocks_.back();
  block.inc_used(reg);
  block.stack_state.emplace_back(reg);
  if (spill_always) Spill(block.stack_height() - 1);
}

void WasmBaselineCompiler::PushRegister(TempRegister tmp_reg) {
  PushRegister(tmp_reg.take_reg());
}

Register WasmBaselineCompiler::GetUnusedRegister(wasm::ValueType type) {
  auto &block = blocks_.back();
  DCHECK_EQ(kWasmI32, type);
  RegList unused_regs = platform_specific_.kCacheRegs & ~block.used_registers;
  DCHECK_NE(0, unused_regs);
  Register reg =
      Register::from_code(base::bits::CountTrailingZeros64(unused_regs));
  DCHECK_EQ(0, block.used_registers & reg.bit());
  return reg;
}

int WasmBaselineCompiler::GetNumUses(Register reg) {
  auto &block = blocks_.back();
  return block.register_use_count[reg.code()];
}

void WasmBaselineCompiler::GetCode(Isolate* isolate, CodeDesc* desc) {
  __ GetCode(isolate, desc);
}
