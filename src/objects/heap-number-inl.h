// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_HEAP_NUMBER_INL_H_
#define V8_OBJECTS_HEAP_NUMBER_INL_H_

#include "src/objects/heap-number.h"

#include "src/objects/objects-inl.h"
#include "src/objects/primitive-heap-object-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

template <typename TBase>
HeapNumberBase<TBase>::HeapNumberBase(Address ptr) : TBase(ptr) {}
OBJECT_CONSTRUCTORS_IMPL(HeapNumber, HeapNumberBase<PrimitiveHeapObject>)
OBJECT_CONSTRUCTORS_IMPL(MutableHeapNumber, HeapNumberBase<HeapObject>)

CAST_ACCESSOR(HeapNumber)
CAST_ACCESSOR(MutableHeapNumber)

template <typename TBase>
double HeapNumberBase<TBase>::value() const {
  return this->template ReadField<double>(kValueOffset);
}

template <typename TBase>
void HeapNumberBase<TBase>::set_value(double value) {
  this->template WriteField<double>(kValueOffset, value);
}

template <typename TBase>
uint64_t HeapNumberBase<TBase>::value_as_bits() const {
  // Bug(v8:8875): HeapNumber's double may be unaligned.
  return base::ReadUnalignedValue<uint64_t>(this->field_address(kValueOffset));
}

template <typename TBase>
void HeapNumberBase<TBase>::set_value_as_bits(uint64_t bits) {
  base::WriteUnalignedValue<uint64_t>(this->field_address(kValueOffset), bits);
}

template <typename TBase>
int HeapNumberBase<TBase>::get_exponent() {
  return ((this->template ReadField<int>(kExponentOffset) & kExponentMask) >>
          kExponentShift) -
         kExponentBias;
}

template <typename TBase>
int HeapNumberBase<TBase>::get_sign() {
  return this->template ReadField<int>(kExponentOffset) & kSignMask;
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_HEAP_NUMBER_INL_H_
