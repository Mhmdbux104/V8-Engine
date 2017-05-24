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

namespace v8 {
namespace internal {
namespace compiler {

class WasmBaselineCompiler {
 public:
  class TempRegister {
   public:
    TempRegister(WasmBaselineCompiler* comp, Register reg)
        : comp_(comp), reg_(reg) {
      comp->blocks_.back().set_used(reg);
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
      if (reg_.is_valid()) comp_->blocks_.back().set_free(reg_);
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

  void GetCode(CodeDesc*);

 private:
  static constexpr RegList kCacheRegs = 1 << 0 |  // rax
                                        1 << 1 |  // rcx
                                        1 << 2 |  // rdx
                                        1 << 3 |  // rbx
                                        1 << 6 |  // rsi
                                        1 << 7;   // rdi

  struct StackSlot {
    enum Type { kRegister, kStack, kConstant };
    Type type;
    union {
      Register reg;
      uint32_t constant;
    };
    StackSlot(Register r) : type(kRegister) { reg = r; }
    StackSlot(uint32_t value) : type(kConstant) { constant = value; }
  };

  struct BlockState {
    std::vector<StackSlot> stack_state;
    RegList used_registers = 0;
    Label label;
    uint32_t label_arity = 0;
    uint32_t exit_arity = 0;
    uint32_t entry_stack_height = 0;

    void InitFrom(const BlockState& parent) {
      stack_state = parent.stack_state;
      used_registers = parent.used_registers;
      entry_stack_height = stack_height();
    }

    void set_used(Register reg) {
      DCHECK(is_free(reg));
      //printf("set_used from %x ", used_registers);
      used_registers |= reg.bit();
      //printf("to %x\n", used_registers);
    }
    void set_free(Register reg) {
      DCHECK(is_used(reg));
      //printf("set_free from %x ", used_registers);
      used_registers &= ~reg.bit();
      //printf("to %x\n", used_registers);
    }
    bool is_used(Register reg) const { return used_registers & reg.bit(); }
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

  void LoadConstant(Register reg, uint32_t value);

  uint32_t current_stack_height() {
    return static_cast<uint32_t>(blocks_.back().stack_height());
  }

  MacroAssembler masm_;
  std::vector<BlockState> blocks_;
  std::vector<wasm::ValueType> locals_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_WASM_BASELINE_H_
