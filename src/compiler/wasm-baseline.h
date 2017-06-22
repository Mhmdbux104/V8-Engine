// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_WASM_BASELINE_H_
#define V8_COMPILER_WASM_BASELINE_H_

#include <memory>

// Clients of this interface shouldn't depend on lots of compiler internals.
// Do not include anything from src/compiler here!
#include "src/frames.h"
#include "src/macro-assembler.h"
#include "src/wasm/wasm-opcodes.h"
#include "src/wasm/wasm-value.h"

#if V8_TARGET_ARCH_X64
#include "src/compiler/x64/wasm-baseline-x64.h"
#else
#error Unsupported architecture.
#endif

namespace v8 {
namespace internal {
namespace compiler {

class WasmBaselineCompiler {
 public:
  class TempRegister {
   public:
    TempRegister(WasmBaselineCompiler* comp, Register reg, bool used)
        : comp_(comp), reg_(reg) {
      DCHECK(used);
      DCHECK_LT(0, comp_->GetNumUses(reg));
    }
    TempRegister(WasmBaselineCompiler* comp, Register reg)
        : comp_(comp), reg_(reg) {
      comp->blocks_.back().inc_used(reg);
    }
    TempRegister(TempRegister&& other) : comp_(other.comp_), reg_(other.reg_) {
      other.reg_ = no_reg;
    }
    ~TempRegister() {
      reset();
    }
    Register reg() { return reg_; }
    Register take_reg() {
      Register reg = reg_;
      reset();
      return reg;
    }
    void reset() {
      if (!reg_.is_valid()) return;
      comp_->blocks_.back().dec_used(reg_);
      reg_ = no_reg;
    }

   private:
    WasmBaselineCompiler* comp_;
    Register reg_;
    DISALLOW_COPY_AND_ASSIGN(TempRegister);
  };

  WasmBaselineCompiler(Isolate* isolate);

  void StartFunction(Vector<wasm::ValueType> locals, uint32_t stack_space);
  void EndFunction();

  Register GetBinaryOpTargetRegister(wasm::ValueType);

  void I32Const(uint32_t value);
  void I32Add();
  void I32Sub();

  void StartBlock(bool is_loop, Vector<wasm::ValueType> types);
  void EndBlock();

  void Br(uint32_t depth);
  void BrIf(uint32_t depth);

  void Return(wasm::ValueType);

  void GetLocal(uint32_t index);
  void SetLocal(uint32_t index);

  void GetCode(Isolate*, CodeDesc*);

 private:
  struct StackSlot {
    enum Location { kRegister, kStack, kConstant };
    Location loc;

    union {
      Register reg;
      uint32_t i32_const;
    };
    StackSlot(Register r) : loc(kRegister) { reg = r; }
    StackSlot(uint32_t value) : loc(kConstant) { i32_const = value; }
  };

  struct BlockState {
    std::vector<StackSlot> stack_state;
    RegList used_registers = 0;
    static constexpr int kMaxRegisterCode = 7;
    int register_use_count[kMaxRegisterCode + 1] = {0};
    Label label;
    uint32_t label_arity = 0;
    uint32_t exit_arity = 0;
    uint32_t entry_stack_height = 0;

    void InitFrom(const BlockState& parent) {
      stack_state = parent.stack_state;
      used_registers = parent.used_registers;
      memcpy(register_use_count, parent.register_use_count,
             sizeof(register_use_count));
      entry_stack_height = stack_height();
    }

    void inc_used(Register reg) {
      used_registers |= reg.bit();
      ++register_use_count[reg.code()];
    }
    // Returns whether this was the last use.
    bool dec_used(Register reg) {
      DCHECK(is_used(reg));
      if (--register_use_count[reg.code()] == 0) {
        used_registers &= ~reg.bit();
        return true;
      }
      return false;
    }
    bool is_used(Register reg) const {
      bool used = used_registers & reg.bit();
      DCHECK_EQ(used, register_use_count[reg.code()] != 0);
      return used;
    }
    bool is_free(Register reg) const { return !is_used(reg); }

    uint32_t stack_height() const {
      return static_cast<uint32_t>(stack_state.size());
    }
  };

  TempRegister PopToRegister(wasm::ValueType);
  void DropTopOfStack();
  void PushRegister(Register reg);
  void PushRegister(TempRegister reg);

  Register GetUnusedRegister(wasm::ValueType);
  int GetNumUses(Register reg);

  void DoControlTransfer(uint32_t depth);

  void DropStackSlot(uint32_t index);
  void TransferStackSlot(const BlockState& target, uint32_t target_index,
                         const BlockState& source, uint32_t source_index);
  void TransferLocals(const BlockState& target);

  void Fill(Register reg, uint32_t index);
  void Spill(uint32_t index);
  void Spill(uint32_t index, Register reg);
  void Spill(uint32_t index, Immediate imm);
  void SpillLocals();
  void EnsureLocalsInRegisters();

  ////////////////////////////////////
  // Platform-specific part.        //
  ////////////////////////////////////

  void LoadConstant(Register, wasm::WasmValue);
  void emit_i32_add(Register dst, Register lhs, Register rhs);
  void emit_i32_sub(Register dst, Register lhs, Register rhs);

  ////////////////////////////////////
  // End of platform-specific part. //
  ////////////////////////////////////

  uint32_t current_stack_height() {
    return static_cast<uint32_t>(blocks_.back().stack_height());
  }

  WasmBaselinePlatformSpecificData platform_specific_;
  MacroAssembler masm_;
  std::vector<BlockState> blocks_;
  std::vector<wasm::ValueType> locals_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_WASM_BASELINE_H_
