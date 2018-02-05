// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/growable-fixed-array.h"

namespace v8 {
namespace internal {

void GrowableFixedArray::Push(Node* const value) {
  CodeStubAssembler* a = assembler_;

  Node* const length = var_length_.value();
  Node* const capacity = var_capacity_.value();

  Label grow(a), store(a);
  a->Branch(a->IntPtrEqual(capacity, length), &grow, &store);

  a->BIND(&grow);
  {
    Node* const new_capacity = NewCapacity(a, capacity);
    Node* const new_array = ResizeFixedArray(length, new_capacity);

    var_capacity_.Bind(new_capacity);
    var_array_.Bind(new_array);
    a->Goto(&store);
  }

  a->BIND(&store);
  {
    Node* const array = var_array_.value();
    a->StoreFixedArrayElement(array, length, value);

    Node* const new_length = a->IntPtrAdd(length, a->IntPtrConstant(1));
    var_length_.Bind(new_length);
  }
}

Node* GrowableFixedArray::ToJSArray(Node* const context) {
  CodeStubAssembler* a = assembler_;

  const ElementsKind kind = PACKED_ELEMENTS;

  Node* const native_context = a->LoadNativeContext(context);
  Node* const array_map = a->LoadJSArrayElementsMap(kind, native_context);

  // Shrink to fit if necessary.
  {
    Label next(a);

    Node* const length = var_length_.value();
    Node* const capacity = var_capacity_.value();

    a->GotoIf(a->WordEqual(length, capacity), &next);

    Node* const array = ResizeFixedArray(length, length);
    var_array_.Bind(array);
    var_capacity_.Bind(length);
    a->Goto(&next);

    a->BIND(&next);
  }

  Node* const result_length = a->SmiTag(length());
  Node* const result = a->AllocateUninitializedJSArrayWithoutElements(
      array_map, result_length, nullptr);

  // Note: We do not currently shrink the fixed array.

  a->StoreObjectField(result, JSObject::kElementsOffset, var_array_.value());

  return result;
}

void GrowableFixedArray::Initialize() {
  CodeStubAssembler* a = assembler_;

  const ElementsKind kind = PACKED_ELEMENTS;

  static const int kInitialArraySize = 8;
  Node* const capacity = a->IntPtrConstant(kInitialArraySize);
  Node* const array = a->AllocateFixedArray(kind, capacity);

  a->FillFixedArrayWithValue(kind, array, a->IntPtrConstant(0), capacity,
                             Heap::kTheHoleValueRootIndex);

  var_array_.Bind(array);
  var_capacity_.Bind(capacity);
  var_length_.Bind(a->IntPtrConstant(0));
}

Node* GrowableFixedArray::NewCapacity(
    CodeStubAssembler* a, compiler::SloppyTNode<IntPtrT> current_capacity) {
  CSA_ASSERT(a, a->IntPtrGreaterThan(current_capacity, a->IntPtrConstant(0)));

  // Growth rate is analog to JSObject::NewElementsCapacity:
  // new_capacity = (current_capacity + (current_capacity >> 1)) + 16.

  Node* const new_capacity = a->IntPtrAdd(
      a->IntPtrAdd(current_capacity, a->WordShr(current_capacity, 1)),
      a->IntPtrConstant(16));

  return new_capacity;
}

Node* GrowableFixedArray::ResizeFixedArray(Node* const element_count,
                                           Node* const new_capacity) {
  CodeStubAssembler* a = assembler_;

  CSA_ASSERT(a, a->IntPtrGreaterThan(element_count, a->IntPtrConstant(0)));
  CSA_ASSERT(a, a->IntPtrGreaterThan(new_capacity, a->IntPtrConstant(0)));
  CSA_ASSERT(a, a->IntPtrGreaterThanOrEqual(new_capacity, element_count));

  Node* const from_array = var_array_.value();

  CodeStubAssembler::ExtractFixedArrayFlags flags;
  flags |= CodeStubAssembler::ExtractFixedArrayFlag::kFixedArrays;
  Node* to_array = a->ExtractFixedArray(from_array, nullptr, element_count,
                                        new_capacity, flags);

  return to_array;
}

}  // namespace internal
}  // namespace v8
