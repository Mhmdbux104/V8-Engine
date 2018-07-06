// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_TYPED_ARRAY_GEN_H_
#define V8_BUILTINS_BUILTINS_TYPED_ARRAY_GEN_H_

#include "torque-generated/builtins-base-from-dsl-gen.h"

namespace v8 {
namespace internal {

class TypedArrayBuiltinsAssembler : public BaseBuiltinsFromDSLAssembler {
 public:
  explicit TypedArrayBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : BaseBuiltinsFromDSLAssembler(state) {}

  TobiNode<JSTypedArray> SpeciesCreateByLength(TobiNode<Context> context,
                                               TobiNode<JSTypedArray> exemplar,
                                               TobiNode<Smi> len,
                                               const char* method_name);

 protected:
  void GenerateTypedArrayPrototypeGetter(Node* context, Node* receiver,
                                         const char* method_name,
                                         int object_offset);
  void GenerateTypedArrayPrototypeIterationMethod(TobiNode<Context> context,
                                                  TobiNode<Object> receiver,
                                                  const char* method_name,
                                                  IterationKind iteration_kind);

  void ConstructByLength(TobiNode<Context> context,
                         TobiNode<JSTypedArray> holder, TobiNode<Object> length,
                         TobiNode<Smi> element_size);
  void ConstructByArrayBuffer(TobiNode<Context> context,
                              TobiNode<JSTypedArray> holder,
                              TobiNode<JSArrayBuffer> buffer,
                              TobiNode<Object> byte_offset,
                              TobiNode<Object> length,
                              TobiNode<Smi> element_size);
  void ConstructByTypedArray(TobiNode<Context> context,
                             TobiNode<JSTypedArray> holder,
                             TobiNode<JSTypedArray> typed_array,
                             TobiNode<Smi> element_size);
  void ConstructByArrayLike(TobiNode<Context> context,
                            TobiNode<JSTypedArray> holder,
                            TobiNode<HeapObject> array_like,
                            TobiNode<Object> initial_length,
                            TobiNode<Smi> element_size,
                            TobiNode<JSReceiver> buffer_constructor);
  void ConstructByIterable(TobiNode<Context> context,
                           TobiNode<JSTypedArray> holder,
                           TobiNode<JSReceiver> iterable,
                           TobiNode<JSReceiver> iterator_fn,
                           TobiNode<Smi> element_size);

  void SetupTypedArray(TobiNode<JSTypedArray> holder, TobiNode<Smi> length,
                       TobiNode<Number> byte_offset,
                       TobiNode<Number> byte_length);
  void AttachBuffer(TobiNode<JSTypedArray> holder,
                    TobiNode<JSArrayBuffer> buffer, TobiNode<Map> map,
                    TobiNode<Smi> length, TobiNode<Number> byte_offset);

  void IterableToListSlowPath(TobiNode<Context> context,
                              TobiNode<Object> iterable,
                              TobiNode<Object> iterator_fn,
                              Variable* created_list);

  TobiNode<Map> LoadMapForType(TobiNode<JSTypedArray> array);
  TobiNode<UintPtrT> CalculateExternalPointer(TobiNode<UintPtrT> backing_store,
                                              TobiNode<Number> byte_offset);
  Node* LoadDataPtr(Node* typed_array);
  TobiNode<BoolT> ByteLengthIsValid(TobiNode<Number> byte_length);

  // Returns true if kind is either UINT8_ELEMENTS or UINT8_CLAMPED_ELEMENTS.
  TobiNode<Word32T> IsUint8ElementsKind(TobiNode<Word32T> kind);

  // Returns true if kind is either BIGINT64_ELEMENTS or BIGUINT64_ELEMENTS.
  TobiNode<Word32T> IsBigInt64ElementsKind(TobiNode<Word32T> kind);

  // Returns the byte size of an element for a TypedArray elements kind.
  TobiNode<IntPtrT> GetTypedArrayElementSize(TobiNode<Word32T> elements_kind);

  TobiNode<JSArrayBuffer> LoadTypedArrayBuffer(
      TobiNode<JSTypedArray> typed_array) {
    return LoadObjectField<JSArrayBuffer>(typed_array,
                                          JSTypedArray::kBufferOffset);
  }

  TobiNode<Object> GetDefaultConstructor(TobiNode<Context> context,
                                         TobiNode<JSTypedArray> exemplar);

  TobiNode<Object> TypedArraySpeciesConstructor(
      TobiNode<Context> context, TobiNode<JSTypedArray> exemplar);

  TobiNode<JSTypedArray> SpeciesCreateByArrayBuffer(
      TobiNode<Context> context, TobiNode<JSTypedArray> exemplar,
      TobiNode<JSArrayBuffer> buffer, TobiNode<Number> byte_offset,
      TobiNode<Smi> len, const char* method_name);

  TobiNode<JSTypedArray> CreateByLength(TobiNode<Context> context,
                                        TobiNode<Object> constructor,
                                        TobiNode<Smi> len,
                                        const char* method_name);

  TobiNode<JSArrayBuffer> GetBuffer(TobiNode<Context> context,
                                    TobiNode<JSTypedArray> array);

  TobiNode<JSTypedArray> ValidateTypedArray(TobiNode<Context> context,
                                            TobiNode<Object> obj,
                                            const char* method_name);

  // Fast path for setting a TypedArray (source) onto another TypedArray
  // (target) at an element offset.
  void SetTypedArraySource(TobiNode<Context> context,
                           TobiNode<JSTypedArray> source,
                           TobiNode<JSTypedArray> target,
                           TobiNode<IntPtrT> offset, Label* call_runtime,
                           Label* if_source_too_large);

  void SetJSArraySource(TobiNode<Context> context, TobiNode<JSArray> source,
                        TobiNode<JSTypedArray> target, TobiNode<IntPtrT> offset,
                        Label* call_runtime, Label* if_source_too_large);

  void CallCMemmove(TobiNode<IntPtrT> dest_ptr, TobiNode<IntPtrT> src_ptr,
                    TobiNode<IntPtrT> byte_length);

  void CallCCopyFastNumberJSArrayElementsToTypedArray(
      TobiNode<Context> context, TobiNode<JSArray> source,
      TobiNode<JSTypedArray> dest, TobiNode<IntPtrT> source_length,
      TobiNode<IntPtrT> offset);

  void CallCCopyTypedArrayElementsToTypedArray(TobiNode<JSTypedArray> source,
                                               TobiNode<JSTypedArray> dest,
                                               TobiNode<IntPtrT> source_length,
                                               TobiNode<IntPtrT> offset);

  void CallCCopyTypedArrayElementsSlice(TobiNode<JSTypedArray> source,
                                        TobiNode<JSTypedArray> dest,
                                        TobiNode<IntPtrT> start,
                                        TobiNode<IntPtrT> end);

  typedef std::function<void(ElementsKind, int, int)> TypedArraySwitchCase;

  void DispatchTypedArrayByElementsKind(
      TobiNode<Word32T> elements_kind,
      const TypedArraySwitchCase& case_function);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_TYPED_ARRAY_GEN_H_
