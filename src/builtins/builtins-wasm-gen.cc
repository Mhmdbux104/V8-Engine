// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/codegen/interface-descriptors.h"
#include "src/objects/objects-inl.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {

class WasmBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit WasmBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

 protected:
  TNode<Object> LoadInstanceFromFrame() {
    return UncheckedCast<Object>(
        LoadFromParentFrame(WasmCompiledFrameConstants::kWasmInstanceOffset));
  }

  TNode<Object> LoadContextFromInstance(TNode<Object> instance) {
    return UncheckedCast<Object>(
        Load(MachineType::AnyTagged(), instance,
             IntPtrConstant(WasmInstanceObject::kNativeContextOffset -
                            kHeapObjectTag)));
  }
};

TF_BUILTIN(WasmStackGuard, WasmBuiltinsAssembler) {
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  TailCallRuntime(Runtime::kWasmStackGuard, context);
}

TF_BUILTIN(WasmStackOverflow, WasmBuiltinsAssembler) {
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  TailCallRuntime(Runtime::kThrowWasmStackOverflow, context);
}

TF_BUILTIN(WasmThrow, WasmBuiltinsAssembler) {
  TNode<Object> exception = Parameter(Descriptor::kException);
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  TailCallRuntime(Runtime::kThrow, context, exception);
}

TF_BUILTIN(WasmRethrow, WasmBuiltinsAssembler) {
  TNode<Object> exception = Parameter(Descriptor::kException);
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  TailCallRuntime(Runtime::kReThrow, context, exception);
}

TF_BUILTIN(WasmAtomicNotify, WasmBuiltinsAssembler) {
  TNode<Uint32T> address = UncheckedParameter<Uint32T>(Descriptor::kAddress);
  auto count = UncheckedParameter<Uint32T>(Descriptor::kCount);

  TNode<Object> instance = LoadInstanceFromFrame();

  // TODO(aseemgarg): Use SMIs if possible for address and count
  TNode<HeapNumber> address_heap =
      AllocateHeapNumberWithValue(ChangeUint32ToFloat64(address));
  TNode<HeapNumber> count_heap =
      AllocateHeapNumberWithValue(ChangeUint32ToFloat64(count));

  TNode<Smi> result_smi = UncheckedCast<Smi>(
      CallRuntime(Runtime::kWasmAtomicNotify, NoContextConstant(), instance,
                  address_heap, count_heap));
  ReturnRaw(SmiToInt32(result_smi));
}

TF_BUILTIN(WasmI32AtomicWait, WasmBuiltinsAssembler) {
  auto address = UncheckedParameter<Uint32T>(Descriptor::kAddress);
  auto expected_value = UncheckedParameter<Int32T>(Descriptor::kExpectedValue);
  auto timeout = UncheckedParameter<Float64T>(Descriptor::kTimeout);

  TNode<Object> instance = LoadInstanceFromFrame();

  // TODO(aseemgarg): Use SMIs if possible for address and expected_value
  TNode<HeapNumber> address_heap =
      AllocateHeapNumberWithValue(ChangeUint32ToFloat64(address));
  TNode<HeapNumber> expected_value_heap =
      AllocateHeapNumberWithValue(ChangeInt32ToFloat64(expected_value));
  TNode<HeapNumber> timeout_heap = AllocateHeapNumberWithValue(timeout);

  TNode<Smi> result_smi = UncheckedCast<Smi>(
      CallRuntime(Runtime::kWasmI32AtomicWait, NoContextConstant(), instance,
                  address_heap, expected_value_heap, timeout_heap));
  ReturnRaw(SmiToInt32(result_smi));
}

TF_BUILTIN(WasmI64AtomicWait, WasmBuiltinsAssembler) {
  auto address = UncheckedParameter<Uint32T>(Descriptor::kAddress);
  auto expected_value_high =
      UncheckedParameter<Uint32T>(Descriptor::kExpectedValueHigh);
  auto expected_value_low =
      UncheckedParameter<Uint32T>(Descriptor::kExpectedValueLow);
  auto timeout = UncheckedParameter<Float64T>(Descriptor::kTimeout);

  TNode<Object> instance = LoadInstanceFromFrame();

  // TODO(aseemgarg): Use SMIs if possible for address and expected_value
  TNode<HeapNumber> address_heap =
      AllocateHeapNumberWithValue(ChangeUint32ToFloat64(address));
  TNode<HeapNumber> expected_value_high_heap =
      AllocateHeapNumberWithValue(ChangeUint32ToFloat64(expected_value_high));
  TNode<HeapNumber> expected_value_low_heap =
      AllocateHeapNumberWithValue(ChangeUint32ToFloat64(expected_value_low));
  TNode<HeapNumber> timeout_heap = AllocateHeapNumberWithValue(timeout);

  TNode<Smi> result_smi = UncheckedCast<Smi>(CallRuntime(
      Runtime::kWasmI64AtomicWait, NoContextConstant(), instance, address_heap,
      expected_value_high_heap, expected_value_low_heap, timeout_heap));
  ReturnRaw(SmiToInt32(result_smi));
}

TF_BUILTIN(WasmMemoryGrow, WasmBuiltinsAssembler) {
  auto num_pages = UncheckedParameter<Int32T>(Descriptor::kNumPages);
  Label num_pages_out_of_range(this, Label::kDeferred);

  TNode<BoolT> num_pages_fits_in_smi =
      IsValidPositiveSmi(ChangeInt32ToIntPtr(num_pages));
  GotoIfNot(num_pages_fits_in_smi, &num_pages_out_of_range);

  TNode<Smi> num_pages_smi = SmiFromInt32(num_pages);
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  TNode<Smi> ret_smi = UncheckedCast<Smi>(
      CallRuntime(Runtime::kWasmMemoryGrow, context, instance, num_pages_smi));
  TNode<Int32T> ret = SmiToInt32(ret_smi);
  ReturnRaw(ret);

  BIND(&num_pages_out_of_range);
  ReturnRaw(Int32Constant(-1));
}

TF_BUILTIN(WasmTableGet, WasmBuiltinsAssembler) {
  auto entry_index = UncheckedParameter<Int32T>(Descriptor::kEntryIndex);
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  Label entry_index_out_of_range(this, Label::kDeferred);

  TNode<BoolT> entry_index_fits_in_smi =
      IsValidPositiveSmi(ChangeInt32ToIntPtr(entry_index));
  GotoIfNot(entry_index_fits_in_smi, &entry_index_out_of_range);

  TNode<Smi> entry_index_smi = SmiFromInt32(entry_index);
  auto table_index_smi = UncheckedParameter<Smi>(Descriptor::kTableIndex);

  TailCallRuntime(Runtime::kWasmFunctionTableGet, context, instance,
                  table_index_smi, entry_index_smi);

  BIND(&entry_index_out_of_range);
  MessageTemplate message_id =
      wasm::WasmOpcodes::TrapReasonToMessageId(wasm::kTrapTableOutOfBounds);
  TailCallRuntime(Runtime::kThrowWasmError, context,
                  SmiConstant(static_cast<int>(message_id)));
}

TF_BUILTIN(WasmTableSet, WasmBuiltinsAssembler) {
  auto entry_index = UncheckedParameter<Int32T>(Descriptor::kEntryIndex);
  TNode<Object> instance = LoadInstanceFromFrame();
  TNode<Object> context = LoadContextFromInstance(instance);
  Label entry_index_out_of_range(this, Label::kDeferred);

  TNode<BoolT> entry_index_fits_in_smi =
      IsValidPositiveSmi(ChangeInt32ToIntPtr(entry_index));
  GotoIfNot(entry_index_fits_in_smi, &entry_index_out_of_range);

  TNode<Smi> entry_index_smi = SmiFromInt32(entry_index);
  auto table_index_smi = UncheckedParameter<Smi>(Descriptor::kTableIndex);
  auto value = UncheckedParameter<Object>(Descriptor::kValue);
  TailCallRuntime(Runtime::kWasmFunctionTableSet, context, instance,
                  table_index_smi, entry_index_smi, value);

  BIND(&entry_index_out_of_range);
  MessageTemplate message_id =
      wasm::WasmOpcodes::TrapReasonToMessageId(wasm::kTrapTableOutOfBounds);
  TailCallRuntime(Runtime::kThrowWasmError, context,
                  SmiConstant(static_cast<int>(message_id)));
}

#define DECLARE_ENUM(name)                                       \
  TF_BUILTIN(ThrowWasm##name, WasmBuiltinsAssembler) {           \
    TNode<Object> instance = LoadInstanceFromFrame();            \
    TNode<Object> context = LoadContextFromInstance(instance);   \
    MessageTemplate message_id =                                 \
        wasm::WasmOpcodes::TrapReasonToMessageId(wasm::k##name); \
    TailCallRuntime(Runtime::kThrowWasmError, context,           \
                    SmiConstant(static_cast<int>(message_id)));  \
  }
FOREACH_WASM_TRAPREASON(DECLARE_ENUM)
#undef DECLARE_ENUM

}  // namespace internal
}  // namespace v8
