// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_BASELINE_LIFTOFF_ASSEMBLER_X64_H_
#define V8_WASM_BASELINE_LIFTOFF_ASSEMBLER_X64_H_

#include "src/wasm/baseline/liftoff-assembler.h"

#include "src/assembler.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace liftoff {

inline Operand GetStackSlot(uint32_t index) {
  // rbp-8 holds the stack marker, rbp-16 is the wasm context, first stack slot
  // is located at rbp-24.
  return Operand(rbp, -24 - 8 * index);
}

}  // namespace liftoff

void LiftoffAssembler::ReserveStackSpace(uint32_t space) {
  stack_space_ = space;
  subl(rsp, Immediate(space));
}

void LiftoffAssembler::LoadConstant(Register reg, WasmValue value) {
  switch (value.type()) {
    case kWasmI32:
      Set(reg, value.to_i32());
      break;
    default:
      UNREACHABLE();
  }
}

void LiftoffAssembler::LoadConstant(DoubleRegister reg, WasmValue value) {
  switch (value.type()) {
    case kWasmF32:
      Move(reg, value.to_f32_boxed().get_bits());
      break;
    default:
      UNREACHABLE();
  }
}

void LiftoffAssembler::LoadpFromContext(Register dst, uint32_t offset) {
  DCHECK_LE(offset, kMaxInt);
  movp(dst, Operand(rbp, -16));
  movp(dst, Operand(dst, offset));
}

void LiftoffAssembler::SpillContext(Register context) {
  movp(Operand(rbp, -16), context);
}

template <LiftoffRegClass rc>
void LiftoffAssembler::Load(Reg<rc> dst, Register src_addr, Register offset_reg,
                            uint32_t offset_imm, int size,
                            PinnedRegScope<kGpReg> pinned) {
  Operand src_op = offset_reg == no_reg
                       ? Operand(src_addr, offset_imm)
                       : Operand(src_addr, offset_reg, times_1, offset_imm);
  if (offset_imm > kMaxInt) {
    // The immediate can not be encoded in the operand. Load it to a register
    // first.
    Register src = GetUnusedRegister<kGpReg>(pinned);
    movl(src, Immediate(offset_imm));
    if (offset_reg != no_reg) {
      emit_ptrsize_add(src, src, offset_reg);
    }
    src_op = Operand(src_addr, src, times_1, 0);
  }
  DCHECK(size == 4 || size == 8);
  if (size == 4) {
    movl(dst, src_op);
  } else {
    movq(dst, src_op);
  }
}

template <LiftoffRegClass rc>
void LiftoffAssembler::Store(Register dst_addr, Register offset_reg,
                             uint32_t offset_imm, Reg<rc> src, int size,
                             PinnedRegScope<kGpReg> pinned) {
  Operand dst_op = offset_reg == no_reg
                       ? Operand(dst_addr, offset_imm)
                       : Operand(dst_addr, offset_reg, times_1, offset_imm);
  if (offset_imm > kMaxInt) {
    // The immediate can not be encoded in the operand. Load it to a register
    // first.
    Register dst = GetUnusedRegister<kGpReg>(pinned);
    movl(dst, Immediate(offset_imm));
    if (offset_reg != no_reg) {
      emit_ptrsize_add(dst, dst, offset_reg);
    }
    dst_op = Operand(dst_addr, dst, times_1, 0);
  }
  DCHECK(size == 4 || size == 8);
  if (size == 4) {
    movl(dst_op, src);
  } else {
    movp(dst_op, src);
  }
}

void LiftoffAssembler::LoadCallerFrameSlot(Register dst,
                                           uint32_t caller_slot_idx) {
  movl(dst, Operand(rbp, 8 + 8 * caller_slot_idx));
}

void LiftoffAssembler::LoadCallerFrameSlot(DoubleRegister dst,
                                           uint32_t caller_slot_idx) {
  // TODO(clemensh): Handle different sizes here.
  Movss(dst, Operand(rbp, 8 + 8 * caller_slot_idx));
}

void LiftoffAssembler::MoveStackValue(uint32_t dst_index, uint32_t src_index,
                                      wasm::ValueType type) {
  DCHECK_NE(dst_index, src_index);
  DCHECK_EQ(kWasmI32, type);
  if (cache_state_.gp.has_unused_register()) {
    Register reg = GetUnusedRegister<kGpReg>();
    Fill(reg, src_index);
    Spill(dst_index, reg);
  } else {
    pushq(liftoff::GetStackSlot(src_index));
    popq(liftoff::GetStackSlot(dst_index));
  }
}

template <>
inline void LiftoffAssembler::MoveToReturnRegister<kLiftoffGpReg>(
    Register reg) {
  // TODO(clemensh): Handle different types here.
  if (reg != rax) movl(rax, reg);
}

template <>
inline void LiftoffAssembler::MoveToReturnRegister<kLiftoffFpReg>(
    DoubleRegister reg) {
  // TODO(clemensh): Handle different types here.
  if (reg != xmm1) Movaps(xmm1, reg);
}

void LiftoffAssembler::Spill(uint32_t index, Register reg) {
  // TODO(clemensh): Handle different sizes here.
  movl(liftoff::GetStackSlot(index), reg);
}

void LiftoffAssembler::Spill(uint32_t index, DoubleRegister reg) {
  // TODO(clemensh): Handle different sizes here.
  Movss(liftoff::GetStackSlot(index), reg);
}

void LiftoffAssembler::Spill(uint32_t index, WasmValue value) {
  // TODO(clemensh): Handle different types here.
  switch (value.type()) {
    case kWasmI32:
      movl(liftoff::GetStackSlot(index), Immediate(value.to_i32()));
      break;
    case kWasmF32:
      movl(liftoff::GetStackSlot(index),
           Immediate(value.to_f32_boxed().get_bits()));
      break;
    default:
      UNIMPLEMENTED();
  }
}

void LiftoffAssembler::Fill(Register reg, uint32_t index) {
  movl(reg, liftoff::GetStackSlot(index));
}

void LiftoffAssembler::Fill(DoubleRegister reg, uint32_t index) {
  // TODO(clemensh): Handle different sizes here.
  Movss(reg, liftoff::GetStackSlot(index));
}

void LiftoffAssembler::emit_i32_add(Register dst, Register lhs, Register rhs) {
  if (lhs != dst) {
    leal(dst, Operand(lhs, rhs, times_1, 0));
  } else {
    addl(dst, rhs);
  }
}

void LiftoffAssembler::emit_ptrsize_add(Register dst, Register lhs,
                                        Register rhs) {
  if (lhs != dst) {
    leap(dst, Operand(lhs, rhs, times_1, 0));
  } else {
    addp(dst, rhs);
  }
}

void LiftoffAssembler::emit_i32_sub(Register dst, Register lhs, Register rhs) {
  if (dst == rhs) {
    negl(dst);
    addl(dst, lhs);
  } else {
    if (dst != lhs) movl(dst, lhs);
    subl(dst, rhs);
  }
}

#define COMMUTATIVE_I32_BINOP(name, instruction)                     \
  void LiftoffAssembler::emit_i32_##name(Register dst, Register lhs, \
                                         Register rhs) {             \
    if (dst == rhs) {                                                \
      instruction##l(dst, lhs);                                      \
    } else {                                                         \
      if (dst != lhs) movl(dst, lhs);                                \
      instruction##l(dst, rhs);                                      \
    }                                                                \
  }

COMMUTATIVE_I32_BINOP(mul, imul)
COMMUTATIVE_I32_BINOP(and, and)
COMMUTATIVE_I32_BINOP(ior, or)
COMMUTATIVE_I32_BINOP(eor, xor)

#undef COMMUTATIVE_I32_BINOP

void LiftoffAssembler::emit_f32_add(XMMRegister dst, XMMRegister lhs,
                                    XMMRegister rhs) {
  if (CpuFeatures::IsSupported(AVX)) {
    CpuFeatureScope scope(this, AVX);
    vaddss(dst, lhs, rhs);
    return;
  }
  if (dst == rhs) {
    addss(dst, lhs);
  } else {
    if (dst != lhs) movaps(dst, lhs);
    addss(dst, rhs);
  }
}

void LiftoffAssembler::emit_f32_sub(XMMRegister dst, XMMRegister lhs,
                                    XMMRegister rhs) {
  if (CpuFeatures::IsSupported(AVX)) {
    CpuFeatureScope scope(this, AVX);
    vsubss(dst, lhs, rhs);
    return;
  }
  if (dst == rhs) {
    movaps(kScratchDoubleReg, rhs);
    movaps(dst, lhs);
    subsd(dst, kScratchDoubleReg);
  } else {
    if (dst != lhs) movaps(dst, lhs);
    subsd(dst, rhs);
  }
}

void LiftoffAssembler::emit_f32_mul(XMMRegister dst, XMMRegister lhs,
                                    XMMRegister rhs) {
  if (CpuFeatures::IsSupported(AVX)) {
    CpuFeatureScope scope(this, AVX);
    vmulss(dst, lhs, rhs);
    return;
  }
  if (dst == rhs) {
    mulss(dst, lhs);
  } else {
    if (dst != lhs) movaps(dst, lhs);
    mulss(dst, rhs);
  }
}

void LiftoffAssembler::JumpIfZero(Register reg, Label* label) {
  testl(reg, reg);
  j(zero, label);
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_BASELINE_LIFTOFF_ASSEMBLER_X64_H_
