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

// Import a few often used types and values.
using compiler::LiftoffAssembler;

constexpr auto kRegister = LiftoffAssembler::VarState::kRegister;
constexpr auto kConstant = LiftoffAssembler::VarState::kConstant;
constexpr auto kStack = LiftoffAssembler::VarState::kStack;

// Implement the LiftoffCompiler in the wasm namespace, to have all wasm
// types available. The LiftoffAssembler is later implemented in the compiler
// namespace.
namespace wasm {

namespace {

#define __ wasm_asm_->

#define TRACE(...)                                                   \
  do {                                                               \
    if (FLAG_trace_wasm_baseline) PrintF("[baseline] " __VA_ARGS__); \
  } while (false)

class LiftoffCompiler {
 public:
  MOVE_ONLY_NO_DEFAULT_CONSTRUCTOR(LiftoffCompiler);

  // TODO(clemensh): Make this a template parameter.
  static constexpr wasm::Decoder::ValidateFlag validate =
      wasm::Decoder::kValidate;

  using Value = ValueBase;

  struct Control : public ControlWithNamedConstructors<Control, Value> {
    MOVE_ONLY_WITH_DEFAULT_CONSTRUCTORS(Control);

    LiftoffAssembler::CacheState label_state;
    // TODO(clemensh): Labels cannot be moved on arm64, but everywhere else.
    // Find a better solution.
    std::unique_ptr<Label> label = base::make_unique<Label>();
  };

  using Decoder = WasmFullDecoder<validate, LiftoffCompiler>;

  LiftoffCompiler(LiftoffAssembler* wasm_asm,
                  compiler::CallDescriptor* call_desc, compiler::ModuleEnv* env)
      : wasm_asm_(wasm_asm), call_desc_(call_desc), env_(env) {
    // The ModuleEnv will be used once we implement calls.
    USE(env_);
  }

  bool ok() const { return ok_; }

  void unsupported(Decoder* decoder, const char* reason) {
    ok_ = false;
    TRACE("unsupported: %s\n", reason);
    decoder->errorf(decoder->pc(), "unsupported baseline operation: %s",
                    reason);
    BindUnboundLabels(decoder);
  }

  void BindUnboundLabels(Decoder* decoder) {
#ifndef DEBUG
    return;
#endif
    // Bind all labels now, otherwise their destructor will fire a DCHECK error
    // if they where referenced before.
    for (uint32_t i = 0, e = decoder->control_depth(); i < e; ++i) {
      Label* label = decoder->control_at(i)->label.get();
      if (!label->is_bound()) __ bind(label);
    }
  }

  void CheckStackSizeLimit(Decoder* decoder) {
    DCHECK_GE(__ cur_state_.stack_height(), __ num_locals_);
    int stack_height = __ cur_state_.stack_height() - __ num_locals_;
    if (stack_height > kMaxValueStackHeight) {
      unsupported(decoder, "value stack grows too large");
    }
  }

  void StartFunction(Decoder* decoder) {
    if (!compiler::kLiftoffAssemblerImplementedOnThisPlatform) {
      unsupported(decoder, "platform");
      return;
    }
    int num_locals = decoder->NumLocals();
    __ set_num_locals(num_locals);
    for (int i = 0; i < num_locals; ++i) {
      __ set_local_type(i, decoder->GetLocalType(i));
    }
  }

  void StartFunctionBody(Decoder* decoder, Control* block) {
    __ EnterFrame(StackFrame::WASM_COMPILED);
    __ ReserveStackSpace(kPointerSize *
                         (__ num_locals_ + kMaxValueStackHeight));
    // Param #0 is the wasm context.
    constexpr uint32_t kFirstActualParameterIndex = 1;
    uint32_t num_params = static_cast<uint32_t>(call_desc_->ParameterCount()) -
                          kFirstActualParameterIndex;
    for (uint32_t i = 0; i < __ num_locals_; ++i) {
      // We can currently only handle i32 parameters and locals.
      if (__ local_type(i) != kWasmI32) {
        unsupported(decoder, "non-i32 param/local");
        return;
      }
    }
    uint32_t param_idx = 0;
    for (; param_idx < num_params; ++param_idx) {
      // First input is the call target.
      constexpr int kParameterStartInInputs = kFirstActualParameterIndex + 1;
      compiler::LinkageLocation param_loc =
          call_desc_->GetInputLocation(param_idx + kParameterStartInInputs);
      if (param_loc.IsRegister()) {
        DCHECK(!param_loc.IsAnyRegister());
        Register param_reg = Register::from_code(param_loc.AsRegister());
        if (param_reg.bit() & __ kGpCacheRegs) {
          // This is a cache register, just use it.
          __ PushRegister(param_reg);
        } else {
          // No cache register. Push to the stack.
          __ Spill(param_idx, param_reg);
          __ cur_state_.stack_state.emplace_back();
        }
      } else if (param_loc.IsCallerFrameSlot()) {
        Register tmp_reg = __ GetUnusedRegister(__ local_type(param_idx));
        __ LoadCallerFrameSlot(tmp_reg, -param_loc.AsCallerFrameSlot());
        __ PushRegister(tmp_reg);
      } else {
        UNIMPLEMENTED();
      }
    }
    for (; param_idx < __ num_locals_; ++param_idx) {
      ValueType type = decoder->GetLocalType(param_idx);
      switch (type) {
        case kWasmI32:
          __ cur_state_.stack_state.emplace_back(0);
          break;
        default:
          UNIMPLEMENTED();
      }
    }
    block->label_state.stack_base = __ num_locals_;
    DCHECK_EQ(__ num_locals_, param_idx);
    DCHECK_EQ(__ num_locals_, __ cur_state_.stack_height());
    CheckStackSizeLimit(decoder);
  }

  void FinishFunction(Decoder* decoder) {}

  void OnFirstError(Decoder* decoder) {
    ok_ = false;
    BindUnboundLabels(decoder);
  }

  void Block(Decoder* decoder, Control* new_block) {
    // Note: This is called for blocks and loops.
    DCHECK_EQ(new_block, decoder->control_at(0));

    new_block->label_state.stack_base = __ cur_state_.stack_height();

    if (new_block->is_loop()) {
      // Loop labels bind at the beginning of the block, block labels at the
      // end.
      __ bind(new_block->label.get());

      // Before entering a loop, spill all locals to the stack, in order to free
      // the cache registers, and to avoid unnecessarily reloading stack values
      // into registers at branches.
      // TODO(clemensh): Come up with a better strategy here, involving
      // pre-analysis of the function.
      __ SpillLocals();

      new_block->label_state.Split(__ cur_state_);
    }
  }

  void Loop(Decoder* decoder, Control* block) { Block(decoder, block); }

  void Try(Decoder* decoder, Control* block) { unsupported(decoder, "try"); }
  void If(Decoder* decoder, const Value& cond, Control* if_block) {
    unsupported(decoder, "if");
  }

  void FallThruTo(Decoder* decoder, Control* c) {
    if (c->merge.reached) {
      __ MergeFullStackWith(c->label_state);
    } else {
      c->label_state.Split(__ cur_state_);
    }
  }

  void PopControl(Decoder* decoder, Control* c) {
    if (!c->is_loop() && c->merge.reached) {
      __ cur_state_.Steal(c->label_state);
    }
    if (!c->label->is_bound()) {
      __ bind(c->label.get());
    }
  }

  void EndControl(Decoder* decoder, Control* c) {}

  void UnOp(Decoder* decoder, WasmOpcode opcode, FunctionSig*,
            const Value& value, Value* result) {
    unsupported(decoder, "unary operation");
  }

  void BinOp(Decoder* decoder, WasmOpcode opcode, FunctionSig*,
             const Value& lhs, const Value& rhs, Value* result) {
    void (LiftoffAssembler::*emit_fn)(Register, Register, Register) = nullptr;
    switch (opcode) {
      case WasmOpcode::kExprI32Add:
        emit_fn = &LiftoffAssembler::emit_i32_add;
      case WasmOpcode::kExprI32Sub:
        if (!emit_fn) emit_fn = &LiftoffAssembler::emit_i32_sub;
      case WasmOpcode::kExprI32Mul:
        if (!emit_fn) emit_fn = &LiftoffAssembler::emit_i32_mul;
      case WasmOpcode::kExprI32And:
        if (!emit_fn) emit_fn = &LiftoffAssembler::emit_i32_and;
      case WasmOpcode::kExprI32Ior:
        if (!emit_fn) emit_fn = &LiftoffAssembler::emit_i32_or;
      case WasmOpcode::kExprI32Xor: {
        if (!emit_fn) emit_fn = &LiftoffAssembler::emit_i32_xor;
        LiftoffAssembler::PinnedRegisterScope pinned_regs;
        Register target_reg =
            pinned_regs.pin(__ GetBinaryOpTargetRegister(kWasmI32));
        Register rhs = pinned_regs.pin(__ PopToRegister(kWasmI32, pinned_regs));
        Register lhs = __ PopToRegister(kWasmI32, pinned_regs);
        (wasm_asm_->*emit_fn)(target_reg, lhs, rhs);
        __ PushRegister(std::move(target_reg));
        break;
      }

      default:
        unsupported(decoder, WasmOpcodes::OpcodeName(opcode));
        break;
    }
  }

  void I32Const(Decoder* decoder, Value* result, int32_t value) {
    __ cur_state_.stack_state.emplace_back(value);
    CheckStackSizeLimit(decoder);
  }

  void I64Const(Decoder* decoder, Value* result, int64_t value) {
    unsupported(decoder, "i64.const");
  }
  void F32Const(Decoder* decoder, Value* result, float value) {
    unsupported(decoder, "f32.const");
  }
  void F64Const(Decoder* decoder, Value* result, double value) {
    unsupported(decoder, "f64.const");
  }

  void Drop(Decoder* decoder, const Value& value) {
    __ DropStackSlot(&__ cur_state_.stack_state.back());
    __ cur_state_.stack_state.pop_back();
  }

  void DoReturn(Decoder* decoder, Vector<Value> values, bool implicit) {
    if (implicit) {
      DCHECK_EQ(1, decoder->control_depth());
      Control* func_block = decoder->control_at(0);
      __ bind(func_block->label.get());
      __ cur_state_.Steal(func_block->label_state);
    }
    if (!values.is_empty()) {
      if (values.size() > 1) unsupported(decoder, "multi-return");
      // TODO(clemensh): Handle other types.
      DCHECK_EQ(kWasmI32, values[0].type);
      Register reg = __ PopToRegister(kWasmI32);
      __ MoveToReturnRegister(reg);
    }
    __ LeaveFrame(StackFrame::WASM_COMPILED);
    __ Ret();
  }

  void GetLocal(Decoder* decoder, Value* result,
                const LocalIndexOperand<validate>& operand) {
    auto& slot = __ cur_state_.stack_state[operand.index];
    switch (slot.loc) {
      case kRegister:
        __ PushRegister(slot.reg);
        break;
      case kConstant:
        __ cur_state_.stack_state.emplace_back(slot.i32_const);
        break;
      case kStack: {
        Register reg = __ GetUnusedRegister(__ local_type(operand.index));
        __ Fill(reg, operand.index);
        __ PushRegister(reg);
      } break;
    }
    CheckStackSizeLimit(decoder);
  }

  void SetLocal(uint32_t local_index, bool is_tee) {
    auto& state = __ cur_state_;
    auto& source_slot = state.stack_state.back();
    auto& target_slot = state.stack_state[local_index];
    switch (source_slot.loc) {
      case kRegister:
        __ DropStackSlot(&target_slot);
        target_slot = source_slot;
        if (is_tee) state.inc_used(target_slot.reg);
        break;
      case kConstant:
        __ DropStackSlot(&target_slot);
        target_slot = source_slot;
        break;
      case kStack: {
        switch (target_slot.loc) {
          case kRegister:
            if (state.register_use_count[target_slot.reg.code()] == 1) {
              __ Fill(target_slot.reg, state.stack_height() - 1);
              break;
            } else {
              state.dec_used(target_slot.reg);
              // and fall through to use a new register.
            }
          case kConstant:
          case kStack: {
            Register target_reg =
                __ GetUnusedRegister(__ local_type(local_index));
            __ Fill(target_reg, state.stack_height() - 1);
            target_slot = LiftoffAssembler::VarState(target_reg);
            state.inc_used(target_reg);
          } break;
        }
        break;
      }
    }
    if (!is_tee) __ cur_state_.stack_state.pop_back();
  }

  void SetLocal(Decoder* decoder, const Value& value,
                const LocalIndexOperand<validate>& operand) {
    SetLocal(operand.index, false);
  }

  void TeeLocal(Decoder* decoder, const Value& value, Value* result,
                const LocalIndexOperand<validate>& operand) {
    SetLocal(operand.index, true);
  }

  void GetGlobal(Decoder* decoder, Value* result,
                 const GlobalIndexOperand<validate>& operand) {
    unsupported(decoder, "get_global");
    /*
    auto* global = &env_->module->globals[operand.index];
    Address global_addr =
        reinterpret_cast<Address>(env_->globals_start + global->offset);
    if (global->type != kWasmI32) return unsupported(decoder, "non-i32 global");
    Register dst = __ GetUnusedRegister(global->type);
    __ Load(dst, global_addr, RelocInfo::WASM_GLOBAL_REFERENCE);
    __ PushRegister(dst);
    */
  }

  void SetGlobal(Decoder* decoder, const Value& value,
                 const GlobalIndexOperand<validate>& operand) {
    unsupported(decoder, "set_global");
    /*
    auto* global = &env_->module->globals[operand.index];
    Address global_addr =
        reinterpret_cast<Address>(env_->globals_start + global->offset);
    if (global->type != kWasmI32) return unsupported(decoder, "non-i32 global");
    LiftoffAssembler::PinnedRegisterScope pinned_regs;
    Register reg = pinned_regs.pin(__ PopToRegister(global->type));
    __ Store(global_addr, reg, pinned_regs, RelocInfo::WASM_GLOBAL_REFERENCE);
    */
  }

  void Unreachable(Decoder* decoder) { unsupported(decoder, "unreachable"); }

  void Select(Decoder* decoder, const Value& cond, const Value& fval,
              const Value& tval, Value* result) {
    unsupported(decoder, "select");
  }

  void BreakTo(Decoder* decoder, Control* target) {
    if (!target->merge.reached) {
      target->label_state.InitMerge(__ cur_state_, __ num_locals_,
                                    target->break_arity());
    }
    __ MergeStackWith(target->label_state, target->break_arity());
    __ jmp(target->label.get());
  }

  void BrIf(Decoder* decoder, const Value& cond, Control* target) {
    Label cont_false;
    Register value = __ PopToRegister(kWasmI32);
    __ JumpIfZero(value, &cont_false);

    BreakTo(decoder, target);
    __ bind(&cont_false);
  }

  void BrTable(Decoder* decoder, const BranchTableOperand<validate>& operand,
               const Value& key) {
    unsupported(decoder, "br_table");
  }
  void Else(Decoder* decoder, Control* if_block) {
    unsupported(decoder, "else");
  }
  void LoadMem(Decoder* decoder, ValueType type, MachineType mem_type,
               const MemoryAccessOperand<validate>& operand, const Value& index,
               Value* result) {
    unsupported(decoder, "memory load");
  }
  void StoreMem(Decoder* decoder, ValueType type, MachineType mem_type,
                const MemoryAccessOperand<validate>& operand,
                const Value& index, const Value& value) {
    unsupported(decoder, "memory store");
  }
  void CurrentMemoryPages(Decoder* decoder, Value* result) {
    unsupported(decoder, "current_memory");
  }
  void GrowMemory(Decoder* decoder, const Value& value, Value* result) {
    unsupported(decoder, "grow_memory");
  }
  void CallDirect(Decoder* decoder,
                  const CallFunctionOperand<validate>& operand,
                  const Value args[], Value returns[]) {
    unsupported(decoder, "call");
  }
  void CallIndirect(Decoder* decoder, const Value& index,
                    const CallIndirectOperand<validate>& operand,
                    const Value args[], Value returns[]) {
    unsupported(decoder, "call_indirect");
  }
  void SimdOp(Decoder* decoder, WasmOpcode opcode, Vector<Value> args,
              Value* result) {
    unsupported(decoder, "simd");
  }
  void SimdLaneOp(Decoder* decoder, WasmOpcode opcode,
                  const SimdLaneOperand<validate>& operand,
                  const Vector<Value> inputs, Value* result) {
    unsupported(decoder, "simd");
  }
  void SimdShiftOp(Decoder* decoder, WasmOpcode opcode,
                   const SimdShiftOperand<validate>& operand,
                   const Value& input, Value* result) {
    unsupported(decoder, "simd");
  }
  void Simd8x16ShuffleOp(Decoder* decoder,
                         const Simd8x16ShuffleOperand<validate>& operand,
                         const Value& input0, const Value& input1,
                         Value* result) {
    unsupported(decoder, "simd");
  }
  void Throw(Decoder* decoder, const ExceptionIndexOperand<validate>&,
             Control* block, const Vector<Value>& args) {
    unsupported(decoder, "throw");
  }
  void CatchException(Decoder* decoder,
                      const ExceptionIndexOperand<validate>& operand,
                      Control* block, Vector<Value> caught_values) {
    unsupported(decoder, "catch");
  }
  void AtomicOp(Decoder* decoder, WasmOpcode opcode, Vector<Value> args,
                const MemoryAccessOperand<validate>& operand, Value* result) {
    unsupported(decoder, "atomicop");
  }

 private:
  LiftoffAssembler* wasm_asm_;
  compiler::CallDescriptor* call_desc_;
  compiler::ModuleEnv* env_;
  bool ok_ = true;

  // TODO(clemensh): Remove this limitation by allocating more stack space if
  // needed.
  static constexpr int kMaxValueStackHeight = 8;
};

class StackTransferRecipe {
 public:
  explicit StackTransferRecipe(LiftoffAssembler* wasm_asm) : asm_(wasm_asm) {}
  ~StackTransferRecipe() { Execute(); }

  void Execute() {
    // TODO(clemensh): Find suitable schedule.
    for (RegisterMove& rm : register_moves) {
      asm_->Move(rm.dst, rm.src);
    }
    for (RegisterLoad& rl : register_loads) {
      if (rl.is_constant_load) {
        asm_->LoadConstant(rl.dst, rl.constant);
      } else {
        asm_->Fill(rl.dst, rl.stack_slot);
      }
    }
  }

  void TransferStackSlot(const LiftoffAssembler::CacheState& dst_state,
                         uint32_t dst_index, uint32_t src_index) {
    const LiftoffAssembler::VarState& dst = dst_state.stack_state[dst_index];
    const LiftoffAssembler::VarState& src =
        asm_->cur_state_.stack_state[src_index];
    switch (dst.loc) {
      case kConstant:
        DCHECK_EQ(dst, src);
        break;
      case kRegister:
        switch (src.loc) {
          case kConstant:
            LoadConstant(dst.reg, WasmValue(src.i32_const));
            break;
          case kRegister:
            if (dst.reg != src.reg) MoveRegister(dst.reg, src.reg);
            break;
          case kStack:
            LoadStackSlot(dst.reg, src_index);
            break;
        }
        break;
      case kStack:
        switch (src.loc) {
          case kConstant:
            // TODO(clemensh): Handle other types than i32.
            asm_->Spill(dst_index, WasmValue(src.i32_const));
            break;
          case kRegister:
            asm_->Spill(dst_index, src.reg);
            break;
          case kStack:
            if (src_index == dst_index) break;
            // TODO(clemensh): Implement other types than i32.
            asm_->MoveStackValue(dst_index, src_index, wasm::kWasmI32);
            break;
        }
    }
  }

  void MoveRegister(Register dst, Register src) {
    register_moves.emplace_back(dst, src);
  }

  void LoadConstant(Register dst, WasmValue value) {
    register_loads.emplace_back(dst, value);
  }

  void LoadStackSlot(Register dst, uint32_t stack_index) {
    register_loads.emplace_back(dst, stack_index);
  }

 private:
  struct RegisterMove {
    Register dst;
    Register src;
    RegisterMove(Register dst, Register src) : dst(dst), src(src) {}
  };
  struct RegisterLoad {
    Register dst;
    bool is_constant_load;  // otherwise load it from the stack.
    union {
      uint32_t stack_slot;
      WasmValue constant;
    };
    RegisterLoad(Register dst, WasmValue constant)
        : dst(dst), is_constant_load(true), constant(constant) {}
    RegisterLoad(Register dst, uint32_t stack_slot)
        : dst(dst), is_constant_load(false), stack_slot(stack_slot) {}
  };

  std::vector<RegisterMove> register_moves;
  std::vector<RegisterLoad> register_loads;
  LiftoffAssembler* asm_;
};

}  // namespace

}  // namespace wasm

namespace compiler {

// Import a few often used types and names.
using wasm::kWasmI32;
using wasm::StackTransferRecipe;
using wasm::ValueType;
using wasm::WasmValue;

// TODO(clemensh): Don't copy the full parent state (this makes us N^2).
void LiftoffAssembler::CacheState::InitMerge(const CacheState& source,
                                             uint32_t num_locals,
                                             uint32_t arity) {
  DCHECK(stack_state.empty());
  DCHECK_GE(source.stack_height(), stack_base);
  stack_state.resize(stack_base + arity);
  auto slot = stack_state.begin();

  // Compute list of all registers holding local values.
  PinnedRegisterScope locals_regs;
  for (auto local_it = source.stack_state.begin(),
            local_end = source.stack_state.begin() + num_locals;
       local_it != local_end; ++local_it) {
    if (local_it->is_reg()) locals_regs.pin(local_it->reg);
  }

  RegList used_regs = 0;
  auto InitStackSlot = [&](const VarState& src, bool needs_unique_reg) {
    Register reg = no_reg;
    if (src.is_reg() &&
        (!needs_unique_reg || (used_regs & src.reg.bit()) == 0)) {
      reg = src.reg;
    } else if (has_unused_register(locals_regs)) {
      reg = unused_register(locals_regs);
    } else {
      DCHECK(slot->is_stack());
      return;
    }
    *slot = VarState(reg);
    ++slot;
    inc_used(reg);
    used_regs |= reg.bit();
  };
  auto source_slot = source.stack_state.begin();
  // Ensure that locals do not share the same register.
  for (uint32_t i = 0; i < num_locals; ++i, ++source_slot) {
    InitStackSlot(*source_slot, true);
  }
  for (uint32_t i = num_locals; i < stack_base; ++i, ++source_slot) {
    InitStackSlot(*source_slot, false);
  }
  DCHECK_GE(source.stack_height(), stack_base + arity);
  source_slot = source.stack_state.end() - arity;
  for (uint32_t i = 0; i < arity; ++i, ++source_slot) {
    InitStackSlot(*source_slot, true);
  }
  DCHECK_EQ(slot, stack_state.end());
  last_spilled_reg = source.last_spilled_reg;
}

void LiftoffAssembler::CacheState::Steal(CacheState& source) {
  stack_state.swap(source.stack_state);
  used_registers = source.used_registers;
  memcpy(register_use_count, source.register_use_count,
         sizeof(register_use_count));
  last_spilled_reg = source.last_spilled_reg;
}

void LiftoffAssembler::CacheState::Split(const CacheState& source) {
  stack_state = source.stack_state;
  used_registers = source.used_registers;
  memcpy(register_use_count, source.register_use_count,
         sizeof(register_use_count));
  last_spilled_reg = source.last_spilled_reg;
}

LiftoffAssembler::LiftoffAssembler(Isolate* isolate)
    : TurboAssembler(isolate, nullptr, 0, CodeObjectRequired::kYes) {}

LiftoffAssembler::~LiftoffAssembler() {
  if (num_locals_ > kInlineLocalTypes) {
    free(more_local_types_);
  }
}

Register LiftoffAssembler::GetBinaryOpTargetRegister(
    ValueType type, PinnedRegisterScope pinned_regs) {
  auto& slot_lhs = *(cur_state_.stack_state.end() - 2);
  auto& slot_rhs = *(cur_state_.stack_state.end() - 1);
  if (slot_lhs.loc == kRegister && GetNumUses(slot_lhs.reg) == 1) {
    return slot_lhs.reg;
  }
  if (slot_rhs.loc == kRegister && GetNumUses(slot_rhs.reg) == 1) {
    return slot_rhs.reg;
  }
  return GetUnusedRegister(type, pinned_regs);
}

void LiftoffAssembler::MergeFullStackWith(CacheState& target) {
  DCHECK_EQ(cur_state_.stack_height(), target.stack_height());
  // TODO(clemensh): Reuse the same StackTransferRecipe object to save some
  // allocations.
  StackTransferRecipe transfers(this);
  for (uint32_t i = 0, e = cur_state_.stack_height(); i < e; ++i) {
    transfers.TransferStackSlot(target, i, i);
  }
}

void LiftoffAssembler::MergeStackWith(CacheState& target, uint32_t arity) {
  // Before: ----------------|------ pop_count -----|--- arity ---|
  //                         ^target_stack_height   ^stack_base   ^stack_height
  // After:  ----|-- arity --|
  //             ^           ^target_stack_height
  //             ^target_stack_base
  uint32_t stack_height = cur_state_.stack_height();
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

void LiftoffAssembler::DropStackSlot(VarState* slot) {
  // The only loc we care about is register. Other types don't occupy anything.
  if (slot->loc != kRegister) return;
  // Free the register, then set the loc to "stack".
  // No need to write back, the value should be dropped.
  cur_state_.dec_used(slot->reg);
  slot->loc = kStack;
}

void LiftoffAssembler::Spill(uint32_t index) {
  auto& slot = cur_state_.stack_state[index];
  switch (slot.loc) {
    case kRegister:
      Spill(index, slot.reg);
      cur_state_.dec_used(slot.reg);
      break;
    case kConstant:
      Spill(index, WasmValue(slot.i32_const));
      break;
    case kStack:
      return;
  }
  slot.loc = kStack;
}

void LiftoffAssembler::SpillLocals() {
  for (uint32_t i = 0; i < num_locals_; ++i) {
    Spill(i);
  }
}

Register LiftoffAssembler::PopToRegister(ValueType type,
                                         PinnedRegisterScope pinned_regs) {
  DCHECK(!cur_state_.stack_state.empty());
  VarState slot = cur_state_.stack_state.back();
  cur_state_.stack_state.pop_back();
  switch (slot.loc) {
    case kRegister:
      cur_state_.dec_used(slot.reg);
      return slot.reg;
    case kConstant: {
      Register reg = GetUnusedRegister(type, pinned_regs);
      LoadConstant(reg, WasmValue(slot.i32_const));
      return reg;
    }
    case kStack: {
      Register reg = GetUnusedRegister(type, pinned_regs);
      Fill(reg, cur_state_.stack_height());
      return reg;
    }
  }
  UNREACHABLE();
}

void LiftoffAssembler::PushRegister(Register reg) {
  cur_state_.inc_used(reg);
  cur_state_.stack_state.emplace_back(reg);
}

Register LiftoffAssembler::GetUnusedRegister(ValueType type,
                                             PinnedRegisterScope pinned_regs) {
  DCHECK_EQ(kWasmI32, type);
  if (cur_state_.has_unused_register(pinned_regs)) {
    return cur_state_.unused_register(pinned_regs);
  }

  // Spill one cached value to free a register.
  Register spill_reg = cur_state_.GetNextSpillReg(pinned_regs);
  int remaining_uses = cur_state_.register_use_count[spill_reg.code()];
  DCHECK_LT(0, remaining_uses);
  for (uint32_t idx = cur_state_.stack_height() - 1;; --idx) {
    DCHECK_GT(cur_state_.stack_height(), idx);
    auto& slot = cur_state_.stack_state[idx];
    if (!slot.is_reg() || slot.reg != spill_reg) continue;
    Spill(idx, spill_reg);
    slot.loc = kStack;
    if (--remaining_uses == 0) break;
  }
  cur_state_.register_use_count[spill_reg.code()] = 0;
  cur_state_.used_registers &= ~spill_reg.bit();
  return spill_reg;
}

int LiftoffAssembler::GetNumUses(Register reg) {
  return cur_state_.register_use_count[reg.code()];
}

void LiftoffAssembler::set_num_locals(uint32_t num_locals) {
  DCHECK_EQ(0, num_locals_);  // only call this once.
  num_locals_ = num_locals;
  if (num_locals > kInlineLocalTypes) {
    more_local_types_ = reinterpret_cast<wasm::ValueType*>(
        malloc(num_locals * sizeof(wasm::ValueType)));
    DCHECK_NOT_NULL(more_local_types_);
  }
}

#undef __
#undef TRACE

}  // namespace compiler
}  // namespace internal
}  // namespace v8
