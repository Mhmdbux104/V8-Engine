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
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {
namespace wasm {

constexpr auto kGpRegister = LiftoffAssembler::VarState::kGpRegister;
constexpr auto kFpRegister = LiftoffAssembler::VarState::kFpRegister;
constexpr auto kConstant = LiftoffAssembler::VarState::kConstant;
constexpr auto kStack = LiftoffAssembler::VarState::kStack;

namespace {

#define __ asm_->

#define TRACE(...)                                            \
  do {                                                        \
    if (FLAG_trace_liftoff) PrintF("[liftoff] " __VA_ARGS__); \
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

  LiftoffCompiler(LiftoffAssembler* liftoff_asm,
                  compiler::CallDescriptor* call_desc, compiler::ModuleEnv* env)
      : asm_(liftoff_asm), call_desc_(call_desc), env_(env) {
    // The ModuleEnv will be used once we implement calls.
    USE(env_);
  }

  bool ok() const { return ok_; }

  void unsupported(Decoder* decoder, const char* reason) {
    ok_ = false;
    TRACE("unsupported: %s\n", reason);
    decoder->errorf(decoder->pc(), "unsupported liftoff operation: %s", reason);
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
    DCHECK_GE(__ cache_state()->stack_height(), __ num_locals());
    int stack_height = __ cache_state()->stack_height() - __ num_locals();
    if (stack_height > kMaxValueStackHeight) {
      unsupported(decoder, "value stack grows too large");
    }
  }

  void StartFunction(Decoder* decoder) {
    int num_locals = decoder->NumLocals();
    __ set_num_locals(num_locals);
    for (int i = 0; i < num_locals; ++i) {
      __ set_local_type(i, decoder->GetLocalType(i));
    }
  }

  template <LiftoffRegClass rc>
  void ProcessParameter(uint32_t param_idx, uint32_t input_location) {
    compiler::LinkageLocation param_loc =
        call_desc_->GetInputLocation(input_location);
    using Reg = LiftoffAssembler::Reg<rc>;
    if (param_loc.IsRegister()) {
      DCHECK(!param_loc.IsAnyRegister());
      Reg param_reg = Reg::from_code(param_loc.AsRegister());
      if (param_reg.bit() & LiftoffAssembler::kCacheRegs<rc>) {
        // This is a cache register, just use it.
        __ PushRegister(param_reg);
      } else {
        // No cache register. Push to the stack.
        __ Spill(param_idx, param_reg);
        __ cache_state()->stack_state.emplace_back();
      }
    } else if (param_loc.IsCallerFrameSlot()) {
      Reg tmp_reg = __ GetUnusedRegister<rc>();
      __ LoadCallerFrameSlot(tmp_reg, -param_loc.AsCallerFrameSlot());
      __ PushRegister(tmp_reg);
    } else {
      UNIMPLEMENTED();
    }
  }

  void ProcessParameter(uint32_t param_idx, uint32_t input_location) {
    LiftoffRegClass rc =
        LiftoffAssembler::reg_class_for(__ local_type(param_idx));
    switch (rc) {
      case kLiftoffGpReg:
        ProcessParameter<kLiftoffGpReg>(param_idx, input_location);
        break;
      case kLiftoffFpReg:
        ProcessParameter<kLiftoffFpReg>(param_idx, input_location);
        break;
      case kLiftoffNoReg:
        UNREACHABLE();
    }
  }

  void StartFunctionBody(Decoder* decoder, Control* block) {
    if (!kLiftoffAssemblerImplementedOnThisPlatform) {
      unsupported(decoder, "platform");
      return;
    }
    __ EnterFrame(StackFrame::WASM_COMPILED);
    __ ReserveStackSpace(kPointerSize *
                         (__ num_locals() + kMaxValueStackHeight));
    // Param #0 is the wasm context.
    constexpr uint32_t kFirstActualParameterIndex = 1;
    uint32_t num_params = static_cast<uint32_t>(call_desc_->ParameterCount()) -
                          kFirstActualParameterIndex;
    for (uint32_t i = 0; i < __ num_locals(); ++i) {
      switch (__ local_type(i)) {
        case kWasmI32:
        case kWasmF32:
          // supported.
          break;
        case kWasmI64:
          unsupported(decoder, "i64 param/local");
          return;
        case kWasmF64:
          unsupported(decoder, "f64 param/local");
          return;
        default:
          unsupported(decoder, "exotic param/local");
          return;
      }
    }
    // First input is the call target.
    constexpr int kParameterStartInInputs = 1;
    // Store the context parameter to a special stack slot.
    compiler::LinkageLocation context_loc =
        call_desc_->GetInputLocation(kParameterStartInInputs);
    DCHECK(context_loc.IsRegister());
    DCHECK(!context_loc.IsAnyRegister());
    Register context_reg = Register::from_code(context_loc.AsRegister());
    __ SpillContext(context_reg);
    uint32_t param_idx = 0;
    for (; param_idx < num_params; ++param_idx) {
      ProcessParameter(param_idx, param_idx + kParameterStartInInputs +
                                      kFirstActualParameterIndex);
    }
    for (; param_idx < __ num_locals(); ++param_idx) {
      ValueType type = decoder->GetLocalType(param_idx);
      switch (type) {
        case kWasmI32:
          __ cache_state()->stack_state.emplace_back(WasmValue(int32_t{0}));
          break;
        case kWasmF32:
          __ cache_state()->stack_state.emplace_back(WasmValue(float{0}));
          break;
        default:
          UNIMPLEMENTED();
      }
    }
    block->label_state.stack_base = __ num_locals();
    DCHECK_EQ(__ num_locals(), param_idx);
    DCHECK_EQ(__ num_locals(), __ cache_state()->stack_height());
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

    new_block->label_state.stack_base = __ cache_state()->stack_height();

    if (new_block->is_loop()) {
      // Before entering a loop, spill all locals to the stack, in order to free
      // the cache registers, and to avoid unnecessarily reloading stack values
      // into registers at branches.
      // TODO(clemensh): Come up with a better strategy here, involving
      // pre-analysis of the function.
      __ SpillLocals();

      // Loop labels bind at the beginning of the block, block labels at the
      // end.
      __ bind(new_block->label.get());

      new_block->label_state.Split(*__ cache_state());
    }
  }

  void Loop(Decoder* decoder, Control* block) { Block(decoder, block); }

  void Try(Decoder* decoder, Control* block) { unsupported(decoder, "try"); }
  void If(Decoder* decoder, const Value& cond, Control* if_block) {
    unsupported(decoder, "if");
  }

  void FallThruTo(Decoder* decoder, Control* c) {
    if (c->end_merge.reached) {
      __ MergeFullStackWith(c->label_state);
    } else {
      c->label_state.Split(*__ cache_state());
    }
  }

  void PopControl(Decoder* decoder, Control* c) {
    if (!c->is_loop() && c->end_merge.reached) {
      __ cache_state()->Steal(c->label_state);
    }
    if (!c->label->is_bound()) {
      __ bind(c->label.get());
    }
  }

  void EndControl(Decoder* decoder, Control* c) {}

  void UnOp(Decoder* decoder, WasmOpcode opcode, FunctionSig*,
            const Value& value, Value* result) {
    unsupported(decoder, WasmOpcodes::OpcodeName(opcode));
  }

  template <LiftoffAssembler::RegClass rc,
            typename Reg = LiftoffAssembler::Reg<rc>>
  void BinOp(void (LiftoffAssembler::*emit_fn)(Reg, Reg, Reg)) {
    LiftoffAssembler::PinnedRegScope<rc> pinned_regs;
    Reg target_reg = pinned_regs.pin(__ GetBinaryOpTargetRegister<rc>());
    Reg rhs_reg = pinned_regs.pin(__ PopToRegister<rc>(pinned_regs));
    Reg lhs_reg = __ PopToRegister<rc>(pinned_regs);
    (asm_->*emit_fn)(target_reg, lhs_reg, rhs_reg);
    __ PushRegister(target_reg);
  }

  void BinOp(Decoder* decoder, WasmOpcode opcode, FunctionSig*,
             const Value& lhs, const Value& rhs, Value* result) {
#define CASE_I32_BINOP(opcode, fn) \
  case WasmOpcode::kExpr##opcode:  \
    return BinOp<kLiftoffGpReg>(&LiftoffAssembler::emit_##fn);
#define CASE_F32_BINOP(opcode, fn)                      \
  case WasmOpcode::kExpr##opcode:                       \
    BinOp<kLiftoffFpReg>(&LiftoffAssembler::emit_##fn); \
    break;
    switch (opcode) {
      CASE_I32_BINOP(I32Add, i32_add)
      CASE_I32_BINOP(I32Sub, i32_sub)
      CASE_I32_BINOP(I32Mul, i32_mul)
      CASE_I32_BINOP(I32And, i32_and)
      CASE_I32_BINOP(I32Ior, i32_ior)
      CASE_I32_BINOP(I32Xor, i32_eor)
      CASE_F32_BINOP(F32Add, f32_add)
      CASE_F32_BINOP(F32Sub, f32_sub)
      CASE_F32_BINOP(F32Mul, f32_mul)
      default:
        return unsupported(decoder, WasmOpcodes::OpcodeName(opcode));
    }
#undef CASE_EMIT_FN
  }

  void I32Const(Decoder* decoder, Value* result, int32_t value) {
    __ cache_state()->stack_state.emplace_back(WasmValue(value));
    CheckStackSizeLimit(decoder);
  }

  void I64Const(Decoder* decoder, Value* result, int64_t value) {
    unsupported(decoder, "i64.const");
  }

  void F32Const(Decoder* decoder, Value* result, float value) {
    __ cache_state()->stack_state.emplace_back(WasmValue(value));
    CheckStackSizeLimit(decoder);
  }

  void F64Const(Decoder* decoder, Value* result, double value) {
    __ cache_state()->stack_state.emplace_back(WasmValue(value));
    CheckStackSizeLimit(decoder);
  }

  void Drop(Decoder* decoder, const Value& value) {
    __ DropStackSlot(&__ cache_state()->stack_state.back());
    __ cache_state()->stack_state.pop_back();
  }

  void DoReturn(Decoder* decoder, Vector<Value> values, bool implicit) {
    if (implicit) {
      DCHECK_EQ(1, decoder->control_depth());
      Control* func_block = decoder->control_at(0);
      __ bind(func_block->label.get());
      __ cache_state()->Steal(func_block->label_state);
    }
    if (!values.is_empty()) {
      if (values.size() > 1) unsupported(decoder, "multi-return");
      auto rc = LiftoffAssembler::reg_class_for(values[0].type);
      if (rc == kLiftoffGpReg) {
        // TODO(clemensh): Handle other types.
        DCHECK_EQ(kWasmI32, values[0].type);
        Register reg = __ PopToRegister<kLiftoffGpReg>();
        __ MoveToReturnRegister<kLiftoffGpReg>(reg);
      } else {
        DCHECK_EQ(kLiftoffFpReg, rc);
        DCHECK_EQ(kWasmF32, values[0].type);
        DoubleRegister reg = __ PopToRegister<kLiftoffFpReg>();
        __ MoveToReturnRegister<kLiftoffFpReg>(reg);
      }
    }
    __ LeaveFrame(StackFrame::WASM_COMPILED);
    __ Ret();
  }

  void GetLocal(Decoder* decoder, Value* result,
                const LocalIndexOperand<validate>& operand) {
    auto& slot = __ cache_state()->stack_state[operand.index];
    // TODO(clemensh): Handle other types.
    DCHECK(operand.type == kWasmI32 || operand.type == kWasmF32);
    switch (slot.loc()) {
      case kGpRegister:
        __ PushRegister(slot.gp_reg());
        break;
      case kFpRegister:
        __ PushRegister(slot.fp_reg());
        break;
      case kConstant:
        __ cache_state()->stack_state.emplace_back(slot.constant());
        break;
      case kStack: {
        auto rc = LiftoffAssembler::reg_class_for(operand.type);
        if (rc == kLiftoffGpReg) {
          Register reg = __ GetUnusedRegister<kLiftoffGpReg>();
          __ Fill(reg, operand.index);
          __ PushRegister(reg);
        } else {
          DCHECK_EQ(kLiftoffFpReg, rc);
          DoubleRegister reg = __ GetUnusedRegister<kLiftoffFpReg>();
          __ Fill(reg, operand.index);
          __ PushRegister(reg);
        }
        break;
      }
    }
    CheckStackSizeLimit(decoder);
  }

  template <LiftoffRegClass rc>
  void LoadTopOfStackIntoNewReg(LiftoffAssembler::VarState& dst_slot) {
    LiftoffAssembler::Reg<rc> target_reg = __ GetUnusedRegister<rc>();
    __ Fill(target_reg, __ cache_state()->stack_height() - 1);
    dst_slot = LiftoffAssembler::VarState(target_reg);
    __ cache_state()->reg_state<rc>().inc_used(target_reg);
  }

  void SetLocalFromStackSlot(LiftoffAssembler::VarState& dst_slot,
                             uint32_t local_index) {
    auto& state = *__ cache_state();
    switch (dst_slot.loc()) {
      case kGpRegister:
        if (state.gp.get_use_count(dst_slot.gp_reg()) > 1) {
          state.gp.dec_used(dst_slot.gp_reg());
          LoadTopOfStackIntoNewReg<kLiftoffGpReg>(dst_slot);
        } else {
          __ Fill(dst_slot.gp_reg(), state.stack_height() - 1);
        }
        break;
      case kFpRegister:
        if (state.fp.get_use_count(dst_slot.fp_reg()) > 1) {
          state.fp.dec_used(dst_slot.fp_reg());
          LoadTopOfStackIntoNewReg<kLiftoffFpReg>(dst_slot);
        } else {
          __ Fill(dst_slot.fp_reg(), state.stack_height() - 1);
        }
        break;
      case kConstant:
      case kStack: {
        LiftoffRegClass rc =
            LiftoffAssembler::reg_class_for(__ local_type(local_index));
        switch (rc) {
          case kLiftoffGpReg:
            LoadTopOfStackIntoNewReg<kLiftoffGpReg>(dst_slot);
            break;
          case kLiftoffFpReg:
            LoadTopOfStackIntoNewReg<kLiftoffFpReg>(dst_slot);
            break;
          case kLiftoffNoReg:
            UNREACHABLE();
        }
        break;
      }
    }
  }

  void SetLocal(uint32_t local_index, bool is_tee) {
    auto& state = *__ cache_state();
    auto& source_slot = state.stack_state.back();
    auto& target_slot = state.stack_state[local_index];
    switch (source_slot.loc()) {
      case kGpRegister:
        __ DropStackSlot(&target_slot);
        target_slot = source_slot;
        if (is_tee) state.gp.inc_used(target_slot.gp_reg());
        break;
      case kFpRegister:
        __ DropStackSlot(&target_slot);
        target_slot = source_slot;
        if (is_tee) state.fp.inc_used(target_slot.fp_reg());
        break;
      case kConstant:
        __ DropStackSlot(&target_slot);
        target_slot = source_slot;
        break;
      case kStack:
        SetLocalFromStackSlot(target_slot, local_index);
        break;
    }
    if (!is_tee) __ cache_state()->stack_state.pop_back();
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
    auto* global = &env_->module->globals[operand.index];
    if (global->type != kWasmI32) return unsupported(decoder, "non-i32 global");
    LiftoffAssembler::PinnedRegScope<kLiftoffGpReg> pinned;
    Register addr = pinned.pin(__ GetUnusedRegister<kLiftoffGpReg>());
    __ LoadpFromContext(addr, offsetof(WasmContext, globals_start));
    Register value = pinned.pin(__ GetUnusedRegister<kLiftoffGpReg>(pinned));
    int size = 1 << ElementSizeLog2Of(global->type);
    __ Load<kLiftoffGpReg>(value, addr, no_reg, global->offset, size, pinned);
    __ PushRegister(value);
    CheckStackSizeLimit(decoder);
  }

  void SetGlobal(Decoder* decoder, const Value& value,
                 const GlobalIndexOperand<validate>& operand) {
    auto* global = &env_->module->globals[operand.index];
    if (global->type != kWasmI32) return unsupported(decoder, "non-i32 global");
    LiftoffAssembler::PinnedRegScope<kLiftoffGpReg> pinned;
    Register addr = pinned.pin(__ GetUnusedRegister<kLiftoffGpReg>());
    __ LoadpFromContext(addr, offsetof(WasmContext, globals_start));
    Register reg = pinned.pin(__ PopToRegister<kLiftoffGpReg>(pinned));
    int size = 1 << ElementSizeLog2Of(global->type);
    __ Store<kLiftoffGpReg>(addr, no_reg, global->offset, reg, size, pinned);
  }

  void Unreachable(Decoder* decoder) { unsupported(decoder, "unreachable"); }

  void Select(Decoder* decoder, const Value& cond, const Value& fval,
              const Value& tval, Value* result) {
    unsupported(decoder, "select");
  }

  void Br(Decoder* decoder, Control* target) {
    if (!target->br_merge()->reached) {
      target->label_state.InitMerge(*__ cache_state(), __ num_locals(),
                                    target->br_merge()->arity);
    }
    __ MergeStackWith(target->label_state, target->br_merge()->arity);
    __ jmp(target->label.get());
  }

  void BrIf(Decoder* decoder, const Value& cond, Control* target) {
    Label cont_false;
    Register value = __ PopToRegister<kLiftoffGpReg>();
    __ JumpIfZero(value, &cont_false);

    Br(decoder, target);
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
               const MemoryAccessOperand<validate>& operand,
               const Value& index_val, Value* result) {
    if (type != kWasmI32) return unsupported(decoder, "non-i32 load");
    if (!FLAG_wasm_trap_handler || !V8_TRAP_HANDLER_SUPPORTED) {
      return unsupported(decoder, "non-traphandler");
    }
    LiftoffAssembler::PinnedRegScope<kLiftoffGpReg> pinned;
    Register index = pinned.pin(__ PopToRegister<kLiftoffGpReg>());
    Register addr = pinned.pin(__ GetUnusedRegister<kLiftoffGpReg>(pinned));
    __ LoadpFromContext(addr, offsetof(WasmContext, mem_start));
    Register value = pinned.pin(__ GetUnusedRegister<kLiftoffGpReg>(pinned));
    int size = 1 << ElementSizeLog2Of(type);
    __ Load<kLiftoffGpReg>(value, addr, index, operand.offset, size, pinned);
    __ PushRegister(value);
    CheckStackSizeLimit(decoder);
  }

  void StoreMem(Decoder* decoder, ValueType type, MachineType mem_type,
                const MemoryAccessOperand<validate>& operand,
                const Value& index_val, const Value& value_val) {
    if (type != kWasmI32) return unsupported(decoder, "non-i32 load");
    if (!FLAG_wasm_trap_handler || !V8_TRAP_HANDLER_SUPPORTED) {
      return unsupported(decoder, "non-traphandler");
    }
    LiftoffAssembler::PinnedRegScope<kLiftoffGpReg> pinned;
    Register value = pinned.pin(__ PopToRegister<kLiftoffGpReg>());
    Register index = pinned.pin(__ PopToRegister<kLiftoffGpReg>(pinned));
    Register addr = pinned.pin(__ GetUnusedRegister<kLiftoffGpReg>(pinned));
    __ LoadpFromContext(addr, offsetof(WasmContext, mem_start));
    int size = 1 << ElementSizeLog2Of(type);
    __ Store<kLiftoffGpReg>(addr, index, operand.offset, value, size, pinned);
    __ PushRegister(value);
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
  LiftoffAssembler* const asm_;
  compiler::CallDescriptor* const call_desc_;
  compiler::ModuleEnv* const env_;
  bool ok_ = true;

  // TODO(clemensh): Remove this limitation by allocating more stack space if
  // needed.
  static constexpr int kMaxValueStackHeight = 8;
};

}  // namespace
}  // namespace wasm

bool compiler::WasmCompilationUnit::ExecuteLiftoffCompilation() {
  base::ElapsedTimer compile_timer;
  if (FLAG_trace_wasm_decode_time) {
    compile_timer.Start();
  }

  Zone zone(isolate_->allocator(), "LiftoffCompilationZone");
  const wasm::WasmModule* module = env_ ? env_->module : nullptr;
  auto* call_desc = compiler::GetWasmCallDescriptor(&zone, func_body_.sig);
  wasm::WasmFullDecoder<wasm::Decoder::kValidate, wasm::LiftoffCompiler>
      decoder(&zone, module, func_body_, &liftoff_.asm_, call_desc, env_);
  decoder.Decode();
  if (!decoder.interface().ok()) {
    // Liftoff compilation failed.
    isolate_->counters()->liftoff_unsupported_functions()->Increment();
    return false;
  }
  if (decoder.failed()) return false;  // Validation error

  if (FLAG_trace_wasm_decode_time) {
    double compile_ms = compile_timer.Elapsed().InMillisecondsF();
    PrintF(
        "wasm-compilation liftoff phase 1 ok: %u bytes, %0.3f ms decode and "
        "compile\n",
        static_cast<unsigned>(func_body_.end - func_body_.start), compile_ms);
  }

  // Record the memory cost this unit places on the system until
  // it is finalized.
  memory_cost_ = liftoff_.asm_.pc_offset();
  isolate_->counters()->liftoff_compiled_functions()->Increment();
  return true;
}

#undef __
#undef TRACE

}  // namespace internal
}  // namespace v8
