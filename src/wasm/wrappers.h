// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WRAPPERS_H_
#define V8_WASM_WRAPPERS_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/wasm-assembler-helpers.h"
#include "src/wasm/turboshaft-graph-interface.h"
#include "src/wasm/wasm-engine.h"

namespace v8::internal::wasm {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

const compiler::turboshaft::TSCallDescriptor* GetBuiltinCallDescriptor(
    Builtin name, Zone* zone);

template <typename Assembler>
class WasmWrapperTSGraphBuilder : public WasmGraphBuilderBase<Assembler> {
  using typename WasmGraphBuilderBase<Assembler>::Any;

  using CallDescriptor = compiler::CallDescriptor;
  using Operator = compiler::Operator;
  using Float32 = compiler::turboshaft::Float32;
  using Float64 = compiler::turboshaft::Float64;
  template <typename... Ts>
  using Label = v8::internal::compiler::turboshaft::Label<Ts...>;
  using LoadOp = compiler::turboshaft::LoadOp;
  using MemoryRepresentation = compiler::turboshaft::MemoryRepresentation;
  using TSBlock = compiler::turboshaft::Block;
  using OpEffects = compiler::turboshaft::OpEffects;
  using OpIndex = compiler::turboshaft::OpIndex;
  using OptionalOpIndex = compiler::turboshaft::OptionalOpIndex;
  using RegisterRepresentation = compiler::turboshaft::RegisterRepresentation;
  template <typename T>
  using ScopedVar = compiler::turboshaft::ScopedVar<T, Assembler>;
  using StoreOp = compiler::turboshaft::StoreOp;
  using TSCallDescriptor = compiler::turboshaft::TSCallDescriptor;
  template <typename... Ts>
  using Tuple = compiler::turboshaft::Tuple<Ts...>;
  template <typename T>
  using V = compiler::turboshaft::V<T>;
  using Variable = compiler::turboshaft::Variable;
  using Word32 = compiler::turboshaft::Word32;
  using WordPtr = compiler::turboshaft::WordPtr;

 public:
  using WasmGraphBuilderBase<Assembler>::Asm;

  WasmWrapperTSGraphBuilder(Zone* zone, Assembler& assembler,
                            const CanonicalSig* sig)
      : WasmGraphBuilderBase<Assembler>(zone, assembler), sig_(sig) {}

  void AbortIfNot(V<Word32> condition, AbortReason abort_reason);
  V<Smi> LoadExportedFunctionIndexAsSmi(V<Object> exported_function_data);
  V<Smi> BuildChangeInt32ToSmi(V<Word32> value);
  V<WordPtr> GetTargetForBuiltinCall(Builtin builtin);

  template <typename Descriptor, typename... Args>
  OpIndex CallBuiltin(Builtin name, OpIndex frame_state,
                      Operator::Properties properties, Args... args);
  template <typename Descriptor, typename... Args>
  OpIndex CallBuiltin(Builtin name, Operator::Properties properties,
                      Args... args);

  V<Number> BuildChangeInt32ToNumber(V<Word32> value);
  V<Number> BuildChangeFloat32ToNumber(V<Float32> value);
  V<Number> BuildChangeFloat64ToNumber(V<Float64> value);

  V<Object> ToJS(OpIndex ret, CanonicalValueType type, V<Context> context);

  // Generate a call to the AllocateJSArray builtin.
  V<JSArray> BuildCallAllocateJSArray(V<Number> array_length,
                                      V<Object> context);

  void BuildCallWasmFromWrapper(Zone* zone, const CanonicalSig* sig,
                                V<Word32> callee,
                                V<HeapObject> implicit_first_arg,
                                const base::Vector<OpIndex> args,
                                base::Vector<OpIndex> returns);
  OpIndex BuildCallAndReturn(V<Context> js_context, V<HeapObject> function_data,
                             base::Vector<OpIndex> args, bool do_conversion);

  void BuildJSToWasmWrapper(bool receiver_is_first_param);
  void BuildWasmToJSWrapper(ImportCallKind kind, int expected_arity,
                            Suspend suspend);

  void BuildCapiCallWrapper();
  V<Word32> BuildSmiShiftBitsConstant();
  V<Word32> BuildSmiShiftBitsConstant32();
  V<Word32> BuildChangeSmiToInt32(OpIndex value);
  V<Float64> HeapNumberToFloat64(V<HeapNumber> input);
  OpIndex FromJSFast(OpIndex input, CanonicalValueType type);
  OpIndex LoadInstanceType(V<Map> map);
  OpIndex BuildCheckString(OpIndex input, OpIndex js_context,
                           CanonicalValueType type);

  V<Float64> BuildChangeTaggedToFloat64(
      OpIndex value, OpIndex context,
      compiler::turboshaft::OptionalOpIndex frame_state);
  OpIndex BuildChangeTaggedToInt32(
      OpIndex value, OpIndex context,
      compiler::turboshaft::OptionalOpIndex frame_state);

#ifdef V8_ENABLE_TURBOFAN
  CallDescriptor* GetBigIntToI64CallDescriptor(bool needs_frame_state);

  OpIndex BuildChangeBigIntToInt64(
      OpIndex input, OpIndex context,
      compiler::turboshaft::OptionalOpIndex frame_state);
#endif

  OpIndex FromJS(V<Object> input, OpIndex context, CanonicalValueType type,
                 OptionalOpIndex frame_state = {});

  bool QualifiesForFastTransform();

#ifdef V8_MAP_PACKING
  V<Map> UnpackMapWord(OpIndex map_word);
#endif

  V<Map> LoadMap(V<Object> object);
  void CanTransformFast(OpIndex input, CanonicalValueType type,
                        TSBlock* slow_path);

  // Must be called in the first block to emit the Parameter ops.
  int AddArgumentNodes(base::Vector<OpIndex> args, int pos,
                       base::SmallVector<OpIndex, 16> wasm_params,
                       const CanonicalSig* sig, V<Context> context);

  OpIndex LoadSharedFunctionInfo(V<Object> js_function);
  OpIndex BuildReceiverNode(OpIndex callable_node, OpIndex native_context,
                            V<Undefined> undefined_node);
  V<Context> LoadContextFromJSFunction(V<JSFunction> js_function);
  V<Object> BuildSuspend(V<Object> value, V<Object> import_data,
                         V<Object> suspender, V<WordPtr>* old_sp,
                         V<WordPtr> old_limit);
  V<FixedArray> BuildMultiReturnFixedArrayFromIterable(OpIndex iterable,
                                                       V<Context> context);
  void SafeStore(int offset, CanonicalValueType type, OpIndex base,
                 OpIndex value);
  V<WordPtr> BuildLoadCallTargetFromExportedFunctionData(
      V<WasmFunctionData> function_data);
  const OpIndex SafeLoad(OpIndex base, int offset, CanonicalValueType type);

 private:
  const CanonicalSig* const sig_;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::wasm

#endif  // V8_WASM_WRAPPERS_H_
