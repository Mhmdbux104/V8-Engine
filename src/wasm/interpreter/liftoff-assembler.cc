// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/interpreter/liftoff-assembler.h"

#include <limits>
#include <ostream>

#include "src/code-factory.h"
#include "src/compiler/linkage.h"
#include "src/frames.h"
#include "src/interface-descriptors.h"
#include "src/interpreter/bytecodes.h"
#include "src/interpreter/interpreter.h"
#include "src/machine-type.h"
#include "src/macro-assembler.h"
#include "src/objects-inl.h"
#include "src/wasm/interpreter/liftoff.h"
#include "src/zone/zone.h"

using namespace v8::internal;
using namespace v8::internal::compiler;
using namespace v8::internal::wasm;

#ifdef DEBUG
#define INIT_VAR(name, rep) name(this, {#name, __FILE__, __LINE__}, rep)
#else
#define INIT_VAR(name, rep) name(this, rep)
#endif

LiftoffAssembler::LiftoffAssembler(CodeAssemblerState* state, WasmOpcode opcode,
                                   Liftoff::HandlerVariant variant)
    : CodeStubAssembler(state),
      handler_index_(Liftoff::GetDispatchTableIndex(opcode, variant)),
      INIT_VAR(accumulator_gp_, MachineRepresentation::kWord64),
      INIT_VAR(accumulator_fp_, MachineRepresentation::kFloat64),
      INIT_VAR(pc_, MachineType::PointerRepresentation()),
      INIT_VAR(sp_, MachineType::PointerRepresentation()),
      INIT_VAR(dispatch_table_, MachineType::PointerRepresentation()),
      INIT_VAR(side_table_, MachineType::PointerRepresentation()) {
#undef INIT_VAR
  if (variant == Liftoff::kGpAccumulator) {
    accumulator_gp_.Bind(Parameter(LiftoffDispatchDescriptor::kAccumulatorGp));
  } else if (variant == Liftoff::kFpAccumulator) {
    UNREACHABLE();
    // accumulator_fp_.Bind(Parameter(LiftoffDispatchDescriptor::kAccumulatorFp));
  }
  pc_.Bind(Parameter(LiftoffDispatchDescriptor::kPc));
  sp_.Bind(Parameter(LiftoffDispatchDescriptor::kSp));
  dispatch_table_.Bind(Parameter(LiftoffDispatchDescriptor::kDispatchTable));
  side_table_.Bind(Parameter(LiftoffDispatchDescriptor::kSideTable));

  RegisterCallGenerationCallbacks([this] { CallPrologue(); },
                                  [this] { CallEpilogue(); });

  if (FLAG_trace_liftoff) {
    TraceOpcode(Runtime::kLiftoffTraceOpcodeEntry);
  }
  // The stack must be aligned to 8 byte.
  CSA_ASSERT(this, Word32BinaryNot(Word32And(sp_.value(), IntPtrConstant(7))));
}

LiftoffAssembler::~LiftoffAssembler() { UnregisterCallGenerationCallbacks(); }

Node* LiftoffAssembler::Pc() { return pc_.value(); }

Node* LiftoffAssembler::Pop(ValueType type) {
  auto& var = GetAccumulatorVariable(type);
  if (var.IsBound()) {
    if (FLAG_trace_liftoff) {
      DoFlushAccumulator(false);
      Node* pc_offset = GetOffsetFromPc(Pc());
      CallRuntime(Runtime::kLiftoffTracePop, GetContext(), sp_.value(),
                  SmiConstant(static_cast<int>(type)));
      pc_.Bind(GetPcFromOffset(pc_offset));
    }
    Node* val = var.value();
    var.Reset();
    return val;
  }

  sp_.Bind(IntPtrSub(sp_.value(), IntPtrConstant(kStackValueSize)));
  if (FLAG_trace_liftoff) {
    DoFlushAccumulator(false);
    Node* pc_offset = GetOffsetFromPc(Pc());
    CallRuntime(Runtime::kLiftoffTracePop, GetContext(), sp_.value(),
                SmiConstant(static_cast<int>(type)));
    pc_.Bind(GetPcFromOffset(pc_offset));
  }
  MachineType mem_type = wasm::WasmOpcodes::MachineTypeFor(type);
  return Load(mem_type, sp_.value());
}

void LiftoffAssembler::Push(Node* value, ValueType type) {
  auto& var = GetAccumulatorVariable(type);
  DoFlushAccumulator(true);
  DCHECK(!var.IsBound());
  var.Bind(value);
  if (FLAG_trace_liftoff) {
    DoFlushAccumulator(false);
    Node* pc_offset = GetOffsetFromPc(Pc());
    CallRuntime(Runtime::kLiftoffTracePush, GetContext(), sp_.value(),
                SmiConstant(static_cast<int>(type)));
    pc_.Bind(GetPcFromOffset(pc_offset));
  }
}

void LiftoffAssembler::CallPrologue() {
  if (!FLAG_debug_code || disable_stack_check_across_call_) return;
  DCHECK(stack_pointer_before_call_ == nullptr);
  stack_pointer_before_call_ = LoadStackPointer();
}

void LiftoffAssembler::CallEpilogue() {
  if (!FLAG_debug_code || disable_stack_check_across_call_) return;
  Node* stack_pointer_after_call = LoadStackPointer();
  Node* stack_pointer_before_call = stack_pointer_before_call_;
  stack_pointer_before_call_ = nullptr;
  AbortIfWordNotEqual(stack_pointer_before_call, stack_pointer_after_call,
                      kUnexpectedStackPointer);
}

void LiftoffAssembler::Advance(int delta) { Advance(IntPtrConstant(delta)); }

void LiftoffAssembler::Advance(Node* delta) {
  pc_.Bind(IntPtrAdd(Pc(), delta));
}

Node* LiftoffAssembler::SkipVarInt(Node* pc) {
  Variable advanced_pc(this, MachineType::PointerRepresentation(), pc);

  Label advance_more(this, &advanced_pc);

  Goto(&advance_more);

  // Advance at least one byte. Then check whether the MSB is set, and
  // potentially advance more.
  Bind(&advance_more);
  Node* current_byte = Load(MachineType::Uint8(), advanced_pc.value());
  Node* has_more = IntPtrGreaterThanOrEqual(current_byte, IntPtrConstant(0x80));
  Node* next_pc = IntPtrAdd(advanced_pc.value(), IntPtrConstant(1));
  advanced_pc.Bind(next_pc);
  GotoIf(has_more, &advance_more);

  return advanced_pc.value();
}

// TODO(clemensh): Refactor this into a template for signed/unsigned and
// different max lengths.
Node* LiftoffAssembler::ReadVarInt32() {
  constexpr int kMaxVarInt32Length = 5;
  VARIABLE(result, MachineRepresentation::kWord32);
  Label sign_extend[] = {Label(this), Label(this), Label(this), Label(this)};
  Label finished(this);

  for (int i = 0; i < kMaxVarInt32Length; ++i) {
    Node* next_byte = Load(MachineType::Uint8(), pc_.value());
    Node* masked_byte = Word32And(next_byte, Int32Constant(0x7f));
    Node* shifted_byte =
        i == 0 ? masked_byte : Word32Shl(masked_byte, Int32Constant(i * 7));
    result.Bind(i == 0 ? shifted_byte : Word32Or(result.value(), shifted_byte));
    pc_.Bind(IntPtrAdd(pc_.value(), IntPtrConstant(1)));
    if (i != kMaxVarInt32Length - 1) {
      Node* highest_bit = Word32And(next_byte, Int32Constant(0x80));
      GotoIfNot(highest_bit, &sign_extend[i]);
    }
  }
  Goto(&finished);

  for (int i = 0; i < 4; ++i) {
    BIND(&sign_extend[i]);
    Node* sign_ext_shift_amount = IntPtrConstant(32 - (i + 1) * 7);
    result.Bind(Word32Sar(Word32Shl(result.value(), sign_ext_shift_amount),
                          sign_ext_shift_amount));
    Goto(&finished);
  }

  //VARIABLE(result, MachineRepresentation::kWord32, Int32Constant(0));
  //VARIABLE(shift, MachineRepresentation::kWord8, Int32Constant(0));
  //Label next(this, {&result, &pc_, &shift});
  //Label sign_extend(this);
  //Label finished(this);

  //Goto(&next);

  //BIND(&next);
  //Node* next_byte = Load(MachineType::Uint8(), pc_.value());
  //Node* masked_byte = Word32And(next_byte, Int32Constant(0x7f));
  //Node* shifted_byte = Word32Shl(masked_byte, shift.value());
  //result.Bind(Word32Or(result.value(), shifted_byte));
  //pc_.Bind(IntPtrAdd(pc_.value(), IntPtrConstant(1)));
  //shift.Bind(Int32Add(shift.value(), IntPtrConstant(7)));
  //Node* highest_bit = Word32And(next_byte, Int32Constant(0x80));
  //Branch(highest_bit, &next, &sign_extend);

  //BIND(&sign_extend);
  //GotoIf(Word32Equal(shift.value(), IntPtrConstant(35)), &finished);
  //Node* sign_ext_shift_amount = IntPtrSub(IntPtrConstant(32), shift.value());
  //result.Bind(Word32Sar(Word32Shl(result.value(), sign_ext_shift_amount),
  //                      sign_ext_shift_amount));
  //Goto(&finished);

  BIND(&finished);
  return result.value();
}

Node* LiftoffAssembler::ReadVarUint32() {
  constexpr int kMaxVarInt32Length = 5;
  VARIABLE(result, MachineRepresentation::kWord32);
  Label finished(this);

  for (int i = 0; i < kMaxVarInt32Length; ++i) {
    Node* next_byte = Load(MachineType::Uint8(), pc_.value());
    Node* masked_byte = Word32And(next_byte, Int32Constant(0x7f));
    Node* shifted_byte =
        i == 0 ? masked_byte : Word32Shl(masked_byte, Int32Constant(i * 7));
    result.Bind(i == 0 ? shifted_byte : Word32Or(result.value(), shifted_byte));
    pc_.Bind(IntPtrAdd(pc_.value(), IntPtrConstant(1)));
    if (i != kMaxVarInt32Length - 1) {
      Node* highest_bit = Word32And(next_byte, Int32Constant(0x80));
      GotoIfNot(highest_bit, &finished);
    }
  }
  Goto(&finished);

  //VARIABLE(result, MachineRepresentation::kWord32, Int32Constant(0));
  //VARIABLE(shift, MachineRepresentation::kWord8, Int32Constant(0));
  //Label next(this, {&result, &pc_, &shift});
  //Label finished(this);

  //Goto(&next);

  //BIND(&next);
  //Node* next_byte = Load(MachineType::Uint8(), pc_.value());
  //Node* masked_byte = Word32And(next_byte, Int32Constant(0x7f));
  //Node* shifted_byte = Word32Shl(masked_byte, shift.value());
  //result.Bind(Word32Or(result.value(), shifted_byte));
  //pc_.Bind(IntPtrAdd(pc_.value(), IntPtrConstant(1)));
  //shift.Bind(Int32Add(shift.value(), IntPtrConstant(7)));
  //Node* highest_bit = Word32And(next_byte, Int32Constant(0x80));
  //Branch(highest_bit, &next, &finished);

  BIND(&finished);
  return result.value();
}

void LiftoffAssembler::TransferControl(Node* pc) {
  ControlTransferInfo info = GetControlTransferInfo(pc);
  DoStackTransfer(info.pop_count, info.target_arity);
  Advance(ChangeInt32ToIntPtr(info.pc_delta));
  Dispatch(0);
}

void LiftoffAssembler::Dispatch(int opcode_length, int num_var_ints) {
  Comment("========= Dispatch");
  if (opcode_length) Advance(opcode_length);
  for (int i = 0; i < num_var_ints; ++i) {
    Comment("========= SkipVarInt");
    pc_.Bind(SkipVarInt(pc_.value()));
  }

  if (FLAG_trace_liftoff) {
    TraceOpcode(Runtime::kLiftoffTraceOpcodeExit);
  }

  // Pass set accumulator values, or any value for unset accumulators.
  // TODO(clemensh): Which node to use for <any value>? Dead?
  DCHECK(!accumulator_gp_.IsBound() || !accumulator_fp_.IsBound());
  Node* acc_gp =
      accumulator_gp_.IsBound() ? accumulator_gp_.value() : Int32Constant(0);
  // Node* acc_fp =
  //    accumulator_fp_.IsBound() ? accumulator_fp_.value() :
  //    Float64Constant(0.);

  Node* target_opcode = Load(MachineType::Uint8(), pc_.value());
  Node* table_offset = IntPtrMul(target_opcode, IntPtrConstant(kPointerSize));
  int variant_offset = Liftoff::kHandlerTableOffset[current_variant()];
  if (variant_offset) {
    table_offset =
        IntPtrAdd(table_offset, IntPtrConstant(variant_offset * kPointerSize));
  }
  Node* handler =
      Load(MachineType::Pointer(), dispatch_table_.value(), table_offset);

  TailCallBytecodeDispatch(LiftoffDispatchDescriptor(isolate()), handler,
                           acc_gp,  // acc_fp,
                           pc_.value(), sp_.value(), dispatch_table_.value(),
                           side_table_.value());
}

Liftoff::HandlerVariant LiftoffAssembler::current_variant() {
  // At most one accumulator is bound (i.e. in use).
  DCHECK(!accumulator_gp_.IsBound() || !accumulator_fp_.IsBound());
  if (accumulator_gp_.IsBound()) return Liftoff::kGpAccumulator;
  if (accumulator_fp_.IsBound()) return Liftoff::kFpAccumulator;
  return Liftoff::kNoAccumulator;
}

void LiftoffAssembler::Abort(BailoutReason bailout_reason) {
  disable_stack_check_across_call_ = true;
  Node* abort_id = SmiTag(Int32Constant(bailout_reason));
  CallRuntime(Runtime::kAbort, GetContext(), abort_id);
  disable_stack_check_across_call_ = false;
}

void LiftoffAssembler::AbortIfWordNotEqual(Node* lhs, Node* rhs,
                                           BailoutReason bailout_reason) {
  Label ok(this), abort(this, Label::kDeferred);
  Branch(WordEqual(lhs, rhs), &ok, &abort);

  Bind(&abort);
  Abort(bailout_reason);
  Goto(&ok);

  Bind(&ok);
}

void LiftoffAssembler::TraceOpcode(Runtime::FunctionId function_id) {
  Node* pc_offset = GetOffsetFromPc(Pc());
  CallRuntime(function_id, GetContext(), SmiTag(pc_offset), side_table_.value(),
              SmiConstant(handler_index_), SmiConstant(current_variant()));
  pc_.Bind(GetPcFromOffset(pc_offset));
}

void LiftoffAssembler::DoFlushAccumulator(bool invalidate) {
  // As most one accumulator is in use.
  DCHECK(!accumulator_fp_.IsBound() || !accumulator_gp_.IsBound());
  CodeAssemblerVariable* var;
  if (accumulator_fp_.IsBound()) {
    var = &accumulator_fp_;
  } else if (accumulator_gp_.IsBound()) {
    var = &accumulator_gp_;
  } else {
    return;
  }
  StoreNoWriteBarrier(MachineRepresentation::kWord64, sp_.value(),
                      var->value());
  if (invalidate) {
    sp_.Bind(IntPtrAdd(sp_.value(), IntPtrConstant(kStackValueSize)));
    var->Reset();
  }
}

CodeStubAssembler::Variable& LiftoffAssembler::GetAccumulatorVariable(
    ValueType type) {
  // As most one accumulator is in use.
  DCHECK(!accumulator_fp_.IsBound() || !accumulator_gp_.IsBound());
  switch (type) {
    case kWasmI32:
    case kWasmI64:
      return accumulator_gp_;
    case kWasmF32:
    case kWasmF64:
      return accumulator_fp_;
    default:
      V8_Fatal(__FILE__, __LINE__, "Unimplemented value type: %d", type);
  }
}

Node* LiftoffAssembler::GetContext() {
  Node* side_table = side_table_.value();
  Node* context =
      LoadFixedArrayElement(side_table, Liftoff::SideTableEntries::kContext);
  return context;
}

Node* LiftoffAssembler::GetModuleBytesStart() {
  Node* side_table = side_table_.value();
  Node* module_bytes = LoadFixedArrayElement(
      side_table, Liftoff::SideTableEntries::kModuleBytes);
  Node* bytes_start =
      IntPtrAdd(module_bytes,
                IntPtrConstant(SeqOneByteString::kHeaderSize - kHeapObjectTag));
  return bytes_start;
}

Node* LiftoffAssembler::GetOffsetFromPc(compiler::Node* pc) {
  Node* bytes_start = GetModuleBytesStart();
  return IntPtrSub(pc, bytes_start);
}

Node* LiftoffAssembler::GetPcFromOffset(compiler::Node* offset) {
  Node* bytes_start = GetModuleBytesStart();
  return IntPtrAdd(bytes_start, offset);
}

void LiftoffAssembler::DoStackTransfer(compiler::Node* pop_count,
                                       compiler::Node* arity) {
  VARIABLE(remaining_arity, MachineRepresentation::kWord32, arity);
  // TODO(clemensh): Create bug about a label which only has a backward branch.
  // I want to create just two labels and jump to the second one, which
  // conditionally jumps back to the first one.
  Label check_more_arity(this, {&sp_, &remaining_arity});
  Label transfer_value(this);
  Label finished(this);

  sp_.Bind(IntPtrSub(sp_.value(), pop_count));
  Goto(&check_more_arity);

  BIND(&check_more_arity);
  Node* is_zero = IntPtrEqual(remaining_arity.value(), IntPtrConstant(0));
  Branch(is_zero, &finished, &transfer_value);

  BIND(&transfer_value);
  sp_.Bind(IntPtrSub(sp_.value(), IntPtrConstant(kStackValueSize)));
  Node* value = Load(MachineType::Uint64(), sp_.value(), pop_count);
  StoreNoWriteBarrier(MachineRepresentation::kWord64, sp_.value(), value);
  remaining_arity.Bind(Int32Sub(remaining_arity.value(), Int32Constant(1)));
  Goto(&check_more_arity);

  BIND(&finished);
}

LiftoffAssembler::ControlTransferInfo LiftoffAssembler::GetControlTransferInfo(
    Node* pc) {
  using Entries = Liftoff::ControlTransferTableEntries;
  Node* side_table = side_table_.value();
  Node* pc_offset = GetOffsetFromPc(pc);
  Node* control_transfer_table = LoadFixedArrayElement(
      side_table, Liftoff::SideTableEntries::kControlTransferTable);
  // TODO(clemensh): Use better hash function.
  Node* hash = pc_offset;
  Node* table_len = LoadAndUntagFixedArrayBaseLength(control_transfer_table);
  // Each entry occupies 4 slots in the FixedArray.
  static_assert(Liftoff::kNumControlTransferTableEntries == 4, "mismatch");
  Node* index_mask = IntPtrSub(table_len, IntPtrConstant(1));
  Node* start_index =
      Word32And(Word32And(hash, index_mask), IntPtrConstant(~3));

  VARIABLE(index, MachineRepresentation::kWord32, start_index);
  Label check_found(this, {&index});
  Label found(this);
  Goto(&check_found);

  BIND(&check_found);
  Node* stored_pc = LoadAndUntagToWord32FixedArrayElement(
      control_transfer_table, index.value(), Entries::kPc * kPointerSize);
  Node* matches = Word32Equal(stored_pc, pc_offset);
  GotoIf(matches, &found);
  index.Bind(
      Word32And(IntPtrAdd(index.value(), IntPtrConstant(4)), index_mask));
  Goto(&check_found);

  BIND(&found);
  Node* pc_delta = LoadAndUntagToWord32FixedArrayElement(
      control_transfer_table, index.value(), Entries::kPcDelta * kPointerSize);
  Node* pop_count = LoadAndUntagToWord32FixedArrayElement(
      control_transfer_table, index.value(), Entries::kPopCount * kPointerSize);
  Node* target_arity = LoadAndUntagToWord32FixedArrayElement(
      control_transfer_table, index.value(),
      Entries::kTargetArity * kPointerSize);
  return {pc_delta, pop_count, target_arity};
}
