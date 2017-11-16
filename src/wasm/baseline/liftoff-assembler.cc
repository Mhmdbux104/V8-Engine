// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/baseline/liftoff-assembler.h"

#include "src/assembler-inl.h"
#include "src/compiler/linkage.h"
#include "src/compiler/wasm-compiler.h"
#include "src/counters.h"
#include "src/macro-assembler-inl.h"
#include "src/wasm/function-body-decoder-impl.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {
namespace wasm {

// Note: "Var" prefix added to avoid jumbo conflicts with liftoff-compiler.cc.
constexpr auto kVarGpRegState = LiftoffAssembler::VarState::kGpRegister;
constexpr auto kVarFpRegState = LiftoffAssembler::VarState::kFpRegister;
constexpr auto kVarConstState = LiftoffAssembler::VarState::kConstant;
constexpr auto kVarStackState = LiftoffAssembler::VarState::kStack;

namespace {

#define __ asm_->

#define TRACE(...)                                            \
  do {                                                        \
    if (FLAG_trace_liftoff) PrintF("[liftoff] " __VA_ARGS__); \
  } while (false)

class StackTransferRecipe {
 public:
  explicit StackTransferRecipe(LiftoffAssembler* wasm_asm) : asm_(wasm_asm) {}
  ~StackTransferRecipe() { Execute(); }

  void Execute() {
    // TODO(clemensh): Find suitable schedule.
    for (auto& rm : gp_register_moves) {
      asm_->Move(rm.dst, rm.src);
    }
    for (auto& rm : fp_register_moves) {
      // TODO(clemensh): Choose between Movess and Movesd.
      asm_->Movss(rm.dst, rm.src);
    }
    for (RegisterLoad& rl : register_loads) {
      switch (rl.type) {
        case kGpConstant:
          asm_->LoadConstant(rl.dst_gp, rl.constant);
          break;
        case kFpConstant:
          asm_->LoadConstant(rl.dst_fp, rl.constant);
          break;
        case kGpStack:
          asm_->Fill(rl.dst_gp, rl.stack_slot);
          break;
        case kFpStack:
          asm_->Fill(rl.dst_fp, rl.stack_slot);
          break;
      }
    }
  }

  void TransferStackSlot(const LiftoffAssembler::CacheState& dst_state,
                         uint32_t dst_index, uint32_t src_index) {
    const LiftoffAssembler::VarState& dst = dst_state.stack_state[dst_index];
    const LiftoffAssembler::VarState& src =
        __ cache_state()->stack_state[src_index];
    switch (dst.loc()) {
      case kVarConstState:
        DCHECK_EQ(dst, src);
        break;
      case kVarGpRegState:
        LoadRegister<LiftoffAssembler::kGpReg>(dst.gp_reg(), src, src_index);
        break;
      case kVarFpRegState:
        LoadRegister<LiftoffAssembler::kFpReg>(dst.fp_reg(), src, src_index);
        break;
      case kVarStackState:
        switch (src.loc()) {
          case kVarConstState:
            // TODO(clemensh): Handle other types than i32.
            asm_->Spill(dst_index, src.constant());
            break;
          case kVarGpRegState:
            asm_->Spill(dst_index, src.gp_reg());
            break;
          case kVarFpRegState:
            asm_->Spill(dst_index, src.fp_reg());
            break;
          case kVarStackState:
            if (src_index == dst_index) break;
            // TODO(clemensh): Implement other types than i32.
            asm_->MoveStackValue(dst_index, src_index, wasm::kWasmI32);
            break;
        }
    }
  }

  template <LiftoffAssembler::RegClass rc>
  void LoadRegister(LiftoffAssembler::Reg<rc> dst,
                    const LiftoffAssembler::VarState& src, uint32_t src_index) {
    switch (src.loc()) {
      case kVarConstState:
        LoadConstant(dst, src.constant());
        break;
      case kVarGpRegState:
      case kVarFpRegState:
        DCHECK_EQ(src.loc(),
                  rc == kLiftoffGpReg ? kVarGpRegState : kVarFpRegState);
        if (dst == src.reg<rc>()) break;
        MoveRegister(dst, src.reg<rc>());
        break;
      case kVarStackState:
        LoadStackSlot(dst, src_index);
        break;
    }
  }

  void MoveRegister(Register dst, Register src) {
    gp_register_moves.emplace_back(dst, src);
  }

  void MoveRegister(DoubleRegister dst, DoubleRegister src) {
    fp_register_moves.emplace_back(dst, src);
  }

  template <typename Reg>
  void LoadConstant(Reg dst, WasmValue value) {
    register_loads.emplace_back(dst, value);
  }

  template <typename Reg>
  void LoadStackSlot(Reg dst, uint32_t stack_index) {
    register_loads.emplace_back(dst, stack_index);
  }

 private:
  // TODO(clemensh): Reduce the size of these structs by packing the fields
  // better.
  template <typename Reg>
  struct RegisterMove {
    Reg dst;
    Reg src;
    RegisterMove(Reg dst, Reg src) : dst(dst), src(src) {}
  };
  enum RegisterLoadType { kGpConstant, kFpConstant, kGpStack, kFpStack };
  struct RegisterLoad {
    RegisterLoadType type;
    union {
      Register dst_gp;
      DoubleRegister dst_fp;
    };
    union {
      uint32_t stack_slot;
      WasmValue constant;
    };
    RegisterLoad(Register dst, WasmValue constant)
        : type(kGpConstant), dst_gp(dst), constant(constant) {}
    RegisterLoad(DoubleRegister dst, WasmValue constant)
        : type(kFpConstant), dst_fp(dst), constant(constant) {}
    RegisterLoad(Register dst, uint32_t stack_slot)
        : type(kGpStack), dst_gp(dst), stack_slot(stack_slot) {}
    RegisterLoad(DoubleRegister dst, uint32_t stack_slot)
        : type(kFpStack), dst_fp(dst), stack_slot(stack_slot) {}
  };

  std::vector<RegisterMove<Register>> gp_register_moves;
  std::vector<RegisterMove<DoubleRegister>> fp_register_moves;
  std::vector<RegisterLoad> register_loads;
  LiftoffAssembler* asm_;
};

}  // namespace

// TODO(clemensh): Don't copy the full parent state (this makes us N^2).
void LiftoffAssembler::CacheState::InitMerge(const CacheState& source,
                                             uint32_t num_locals,
                                             uint32_t arity) {
  DCHECK(stack_state.empty());
  DCHECK_GE(source.stack_height(), stack_base);
  stack_state.resize(stack_base + arity);
  auto slot = stack_state.begin();

  // TODO(clemensh): Avoid using registers which are already in use in source.
  PinnedRegScope<kGpReg> used_gp_regs;
  auto InitStackSlot = [this, &used_gp_regs, &slot](const VarState& src) {
    Register reg = no_reg;
    // TODO(clemensh): We need type information here in order to decide which
    // type or register to use.
    DCHECK(!src.is_fp_reg());  // unimplemented.
    if (src.is_gp_reg() && !used_gp_regs.has(src.gp_reg())) {
      reg = src.gp_reg();
    } else if (gp.has_unused_register(used_gp_regs)) {
      reg = gp.unused_register(used_gp_regs);
    } else {
      // Keep this a stack slot (which is the initial value).
      DCHECK(slot->is_stack());
      ++slot;
      return;
    }
    *slot = VarState(reg);
    ++slot;
    gp.inc_used(reg);
    used_gp_regs.pin(reg);
  };

  auto source_slot = source.stack_state.begin();
  for (uint32_t i = 0; i < stack_base; ++i, ++source_slot) {
    InitStackSlot(*source_slot);
  }
  DCHECK_GE(source.stack_height(), stack_base + arity);
  source_slot = source.stack_state.end() - arity;
  for (uint32_t i = 0; i < arity; ++i, ++source_slot) {
    InitStackSlot(*source_slot);
  }
  DCHECK_EQ(slot, stack_state.end());
  gp.set_last_spilled_reg(source.gp.get_last_spilled_reg());
}

void LiftoffAssembler::CacheState::Steal(CacheState& source) {
  stack_state.swap(source.stack_state);
  gp.CopyFrom(source.gp);
  fp.CopyFrom(source.fp);
}

void LiftoffAssembler::CacheState::Split(const CacheState& source) {
  stack_state = source.stack_state;
  gp.CopyFrom(source.gp);
  fp.CopyFrom(source.fp);
}

LiftoffAssembler::LiftoffAssembler(Isolate* isolate)
    : TurboAssembler(isolate, nullptr, 0, CodeObjectRequired::kYes) {}

LiftoffAssembler::~LiftoffAssembler() {
  if (num_locals_ > kInlineLocalTypes) {
    free(more_local_types_);
  }
}

void LiftoffAssembler::MergeFullStackWith(CacheState& target) {
  DCHECK_EQ(cache_state_.stack_height(), target.stack_height());
  // TODO(clemensh): Reuse the same StackTransferRecipe object to save some
  // allocations.
  StackTransferRecipe transfers(this);
  for (uint32_t i = 0, e = cache_state_.stack_height(); i < e; ++i) {
    transfers.TransferStackSlot(target, i, i);
  }
}

void LiftoffAssembler::MergeStackWith(CacheState& target, uint32_t arity) {
  // Before: ----------------|------ pop_count -----|--- arity ---|
  //                         ^target_stack_height   ^stack_base   ^stack_height
  // After:  ----|-- arity --|
  //             ^           ^target_stack_height
  //             ^target_stack_base
  uint32_t stack_height = cache_state_.stack_height();
  uint32_t target_stack_height = target.stack_height();
  uint32_t stack_base = stack_height - arity;
  uint32_t target_stack_base = target_stack_height - arity;
  StackTransferRecipe transfers(this);
  for (uint32_t i = 0; i < target_stack_base; ++i) {
    transfers.TransferStackSlot(target, i, i);
  }
  for (uint32_t i = 0; i < arity; ++i) {
    transfers.TransferStackSlot(target, target_stack_base + i, stack_base + i);
  }
}

void LiftoffAssembler::Spill(uint32_t index) {
  auto& slot = cache_state_.stack_state[index];
  switch (slot.loc()) {
    case kVarStackState:
      return;
    case kVarGpRegState:
      Spill(index, slot.gp_reg());
      cache_state_.gp.dec_used(slot.gp_reg());
      break;
    case kVarFpRegState:
      Spill(index, slot.fp_reg());
      cache_state_.fp.dec_used(slot.fp_reg());
      break;
    case kVarConstState:
      Spill(index, slot.constant());
      break;
  }
  slot = VarState();
}

void LiftoffAssembler::SpillLocals() {
  for (uint32_t i = 0; i < num_locals_; ++i) {
    Spill(i);
  }
}

void LiftoffAssembler::set_num_locals(uint32_t num_locals) {
  DCHECK_EQ(0, num_locals_);  // only call this once.
  num_locals_ = num_locals;
  if (num_locals > kInlineLocalTypes) {
    more_local_types_ =
        reinterpret_cast<ValueType*>(malloc(num_locals * sizeof(ValueType)));
    DCHECK_NOT_NULL(more_local_types_);
  }
}

#undef __
#undef TRACE

}  // namespace wasm
}  // namespace internal
}  // namespace v8
