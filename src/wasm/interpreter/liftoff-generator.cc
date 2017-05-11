// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/interpreter/liftoff-generator.h"

#include <array>
#include <tuple>

#include "src/builtins/builtins-arguments-gen.h"
#include "src/builtins/builtins-constructor-gen.h"
#include "src/builtins/builtins-forin-gen.h"
#include "src/code-events.h"
#include "src/code-factory.h"
#include "src/compiler/linkage.h"
#include "src/factory.h"
#include "src/ic/accessor-assembler.h"
#include "src/ic/binary-op-assembler.h"
#include "src/objects-inl.h"
#include "src/wasm/interpreter/liftoff-assembler.h"
#include "src/wasm/interpreter/liftoff.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-opcodes.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

namespace {

using compiler::Node;
typedef CodeStubAssembler::Label Label;
typedef CodeStubAssembler::Variable Variable;

#define WASM_INTERP_HANDLER(name)                                             \
  class Wasm##name##Assembler : public LiftoffAssembler {                     \
   public:                                                                    \
    explicit Wasm##name##Assembler(compiler::CodeAssemblerState* state,       \
                                   WasmOpcode opcode,                         \
                                   Liftoff::HandlerVariant variant)           \
        : LiftoffAssembler(state, opcode, variant) {}                         \
    static void Generate(compiler::CodeAssemblerState*,                       \
                         Liftoff::HandlerVariant);                            \
                                                                              \
   private:                                                                   \
    void GenerateImpl();                                                      \
    DISALLOW_COPY_AND_ASSIGN(Wasm##name##Assembler);                          \
  };                                                                          \
  void Wasm##name##Assembler::Generate(compiler::CodeAssemblerState* state,   \
                                       Liftoff::HandlerVariant variant) {     \
    Wasm##name##Assembler assembler(state, WasmOpcode::kExpr##name, variant); \
    assembler.GenerateImpl();                                                 \
  }                                                                           \
  void Wasm##name##Assembler::GenerateImpl()

WASM_INTERP_HANDLER(I32Const) {
  FlushAccumulator();
  Advance(1);
  Node* i32_const = ReadVarInt32();
  Push(i32_const, kWasmI32);
  Dispatch(0);
}

WASM_INTERP_HANDLER(I32Add) {
  Node* rhs = Pop(kWasmI32);
  Node* lhs = Pop(kWasmI32);
  Node* result = Int32Add(lhs, rhs);
  Push(result, kWasmI32);
  Dispatch(1);
}

WASM_INTERP_HANDLER(I32Sub) {
  Node* rhs = Pop(kWasmI32);
  Node* lhs = Pop(kWasmI32);
  Node* result = Int32Sub(lhs, rhs);
  Push(result, kWasmI32);
  Dispatch(1);
}

WASM_INTERP_HANDLER(I32Eqz) {
  Node* value = Pop(kWasmI32);
  Node* zero_value = Int32Constant(0);
  Node* result = Word32Equal(value, zero_value);
  Push(result, kWasmI32);
  Dispatch(1);
}

WASM_INTERP_HANDLER(Br) {
  FlushAccumulator();
  TransferControl(Pc());
}

WASM_INTERP_HANDLER(BrIf) {
  Label do_break(this);

  Node* value = Pop(kWasmI32);
  Node* zero_value = Int32Constant(0);
  Node* cond_false = Word32Equal(value, zero_value);

  GotoIfNot(cond_false, &do_break);
  Dispatch(1, 1);

  Bind(&do_break);
  TransferControl(Pc());
}

WASM_INTERP_HANDLER(Return) {
  Node* call_target = HeapConstant(isolate()->builtins()->LeaveLiftoffFrame());
  Node* call_entry =
      IntPtrAdd(BitcastTaggedToWord(call_target),
                IntPtrConstant(Code::kHeaderSize - kHeapObjectTag));
  TailCallBytecodeDispatch(LeaveLiftoffFrameDescriptor(isolate()), call_entry);
}

WASM_INTERP_HANDLER(GetLocal) {
  FlushAccumulator();
  Advance(1);
  Node* local_index = ReadVarUint32();
  Node* local_offset =
      IntPtrSub(IntPtrMul(local_index, IntPtrConstant(-kStackValueSize)),
                IntPtrConstant(16));
  // We don't know the type of the local variable, so just copy over the 8 byte
  // from the locals region to the value stack.
  Node* local_val =
      Load(MachineType::Uint64(), LoadParentFramePointer(), local_offset);
  Push(local_val, kWasmI64);
  FlushAccumulator();
  Dispatch(0);
}

WASM_INTERP_HANDLER(SetLocal) {
  FlushAccumulator();
  Advance(1);
  Node* local_index = ReadVarUint32();
  Node* local_offset =
      IntPtrSub(IntPtrMul(local_index, IntPtrConstant(-kStackValueSize)),
                IntPtrConstant(16));
  // We don't know the type of the local variable, so just copy over the 8 byte
  // from the value stack to the local region.
  Node* value = Pop(kWasmI64);
  StoreNoWriteBarrier(MachineRepresentation::kWord64, LoadParentFramePointer(),
                      local_offset, value);
  Dispatch(0);
}

WASM_INTERP_HANDLER(Nop) { Dispatch(1); }

WASM_INTERP_HANDLER(Block) { Dispatch(2); }

Handle<Code> GenerateCodeFromAssemblerState(Isolate* isolate,
                                            CodeAssemblerState* state) {
  Handle<Code> code = compiler::CodeAssembler::GenerateCode(state);
  PROFILE(isolate, CodeCreateEvent(CodeEventListener::BYTECODE_HANDLER_TAG,
                                   AbstractCode::cast(*code), state->name()));
#ifdef ENABLE_DISASSEMBLER
  if (FLAG_trace_liftoff_codegen) {
    OFStream os(stdout);
    code->Disassemble(state->name(), os);
    os << std::flush;
  }
#endif  // ENABLE_DISASSEMBLER

  return code;
}

}  // namespace

Handle<Code> wasm::GenerateOpcodeHandler(Isolate* isolate, WasmOpcode opcode,
                                         Liftoff::HandlerVariant variant) {
  Zone zone(isolate->allocator(), ZONE_NAME);
  LiftoffDispatchDescriptor descriptor(isolate);

  char handler_name[32];
  CHECK(Liftoff::GetOpcodeHandlerName(opcode, variant,
                                      ArrayVector(handler_name)));

  // TODO(wasm): Fix this for multi-return.
  size_t result_size = 0;  // opcode == kExprReturn ? 1 : 0;
  compiler::CodeAssemblerState state(isolate, &zone, descriptor,
                                     Code::ComputeFlags(Code::BYTECODE_HANDLER),
                                     handler_name, result_size);

  switch (opcode) {
#define CALL_GENERATOR(name, ...)                     \
  case WasmOpcode::kExpr##name:                       \
    Wasm##name##Assembler::Generate(&state, variant); \
    break;
    // TODO(clemensh): Enable for all opcodes.
    //FOREACH_OPCODE(CALL_GENERATOR);
    CALL_GENERATOR(I32Const)
    CALL_GENERATOR(I32Add)
    CALL_GENERATOR(I32Sub)
    CALL_GENERATOR(I32Eqz)
    CALL_GENERATOR(Br)
    CALL_GENERATOR(BrIf)
    CALL_GENERATOR(Return)
    CALL_GENERATOR(GetLocal)
    CALL_GENERATOR(SetLocal)
    CALL_GENERATOR(Nop)
    CALL_GENERATOR(Block)
#undef CALL_GENERATOR
    // TODO(clemensh): Remove once all opcodes are implemented.
    default:
      UNIMPLEMENTED();
      break;
  }

  return GenerateCodeFromAssemblerState(isolate, &state);
}

Handle<Code> wasm::BuildWasmLiftoffEntry(Isolate* isolate,
                                         Handle<WasmInstanceObject> instance,
                                         uint32_t func_index,
                                         wasm::FunctionSig* sig) {
  Zone zone(isolate->allocator(), ZONE_NAME);
  compiler::CallDescriptor* descriptor =
      ModuleEnv::GetWasmCallDescriptor(&zone, sig);
  // TODO(clemensh): Introduce special code kind?
  CodeAssemblerState assembler_state(isolate, &zone, descriptor,
                                     Code::ComputeFlags(Code::WASM_FUNCTION, 0),
                                     "wasm-liftoff-entry");
  CodeStubAssembler assembler(&assembler_state);

  // Get / generate the control transfer side table.
  Node* zero_context = assembler.SmiConstant(Smi::kZero);
  Node* side_table = assembler.CallRuntime(
      Runtime::kGetLiftoffSideTable, zero_context,
      assembler.HeapConstant(Handle<HeapObject>::cast(instance)),
      assembler.SmiConstant(Smi::FromInt(func_index)));
  Node* stack_size = assembler.SmiToWord32(
      assembler.LoadFixedArrayElement(side_table, Liftoff::kStackSize));

  // TODO(clemensh): Handle parameters / return values.

  // Now call the builtin which builds the frame, sets up everything for
  // executint the respective function, and then then jumps to the first
  // opcode handler.
  Node* call_target =
      assembler.HeapConstant(isolate->builtins()->EnterLiftoffFrame());
  Node* call_entry = assembler.IntPtrAdd(
      assembler.BitcastTaggedToWord(call_target),
      assembler.IntPtrConstant(Code::kHeaderSize - kHeapObjectTag));
  assembler.CallBytecodeDispatch(EnterLiftoffFrameDescriptor(isolate),
                                 call_entry, side_table, stack_size);

  assembler.Return(assembler.Int64Constant(0));

  //assembler.CallBytecodeDispatch(LiftoffDispatchDescriptor(isolate),
  //                               handler_entry, acc_gp, acc_fp, pc, sp,
  //                               dispatch_table, side_table);

  return GenerateCodeFromAssemblerState(isolate, &assembler_state);
}
