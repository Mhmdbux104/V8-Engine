// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-dynamic-ccall-gen.h"

namespace v8 {
namespace internal {

using compiler::Node;
template <class T>
using TNode = compiler::TNode<T>;

void DynamicCCallBuiltinsAssembler::SetDynamicFunctionTable(
    TNode<UintPtrT> function_table) {
  TNode<ExternalReference> function_table_address =
      ExternalConstant(ExternalReference::Create(reinterpret_cast<Address>(
          isolate()->isolate_data()->dynamic_function_table_address())));
  Store(function_table_address, function_table);
}

TNode<RawPtrT> DynamicCCallBuiltinsAssembler::LoadDynamicFunction(int index) {
  TNode<ExternalReference> function_table_address =
      ExternalConstant(ExternalReference::Create(reinterpret_cast<Address>(
          isolate()->isolate_data()->dynamic_function_table_address())));

  TNode<RawPtrT> function_table = UncheckedCast<RawPtrT>(
      Load(MachineType::Pointer(), function_table_address));

  TNode<RawPtrT> function =
      UncheckedCast<RawPtrT>(Load(MachineType::Pointer(), function_table,
                                  IntPtrConstant(index * sizeof(void*))));

  return function;
}

TNode<RawPtrT> DynamicCCallBuiltinsAssembler::LoadScriptWrappable(
    TNode<HeapObject> object) {
  return UncheckedCast<RawPtrT>(LoadObjectField(
      object,
      // HACK: This is the offset to where the ScriptWrappable pointer is stored
      // in Chrome.
      Internals::kJSObjectHeaderSize + (Internals::kEmbedderDataSlotSize * 1),
      MachineType::Pointer()));
}

}  // namespace internal
}  // namespace v8
