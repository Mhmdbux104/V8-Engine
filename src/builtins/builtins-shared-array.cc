// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/js-shared-array-inl.h"

namespace v8 {
namespace internal {

// kMaxJSSharedArraySize is hardcoded to a value upper bounded by
// FixedArrayBase::GetMaxLengthForNewSpaceAllocation in all platforms.
constexpr int kMaxJSSharedArraySize = 16383;
// static_assert(kMaxJSSharedArraySize <=
//               (kMaxRegularHeapObjectSize - FixedArrayBase::kHeaderSize) >>
//               kTaggedSizeLog2);

BUILTIN(SharedArrayConstructor) {
  DCHECK(FLAG_shared_string_table);

  DCHECK_EQ(FixedArrayBase::kHeaderSize, 8);
  DCHECK_LE(kMaxJSSharedArraySize,
              (kMaxRegularHeapObjectSize - FixedArrayBase::kHeaderSize) >>
              kTaggedSizeLog2);
  HandleScope scope(isolate);
  auto* factory = isolate->factory();

  Handle<Object> length_arg = args.atOrUndefined(isolate, 1);
  Handle<Object> length_number;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, length_number,
                                     Object::ToInteger(isolate, length_arg));
  if (!length_number->IsSmi()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewRangeError(MessageTemplate::kSharedArraySizeOutOfRange));
  }

  int length = Handle<Smi>::cast(length_number)->value();
  if (length < 0 || length > kMaxJSSharedArraySize) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewRangeError(MessageTemplate::kSharedArraySizeOutOfRange));
  }

  Handle<FixedArrayBase> storage =
      factory->NewFixedArray(length, AllocationType::kSharedOld);

  Handle<JSSharedArray> instance = Handle<JSSharedArray>::cast(
      factory->NewJSObject(args.target(), AllocationType::kSharedOld));
  instance->set_elements(*storage);
  PropertyDetails details(PropertyKind::kData, ALL_ATTRIBUTES_MASK,
                          PropertyLocation::kField, PropertyConstness::kConst,
                          Representation::Tagged(), 0);
  instance->WriteToField(InternalIndex(0), details, *length_number);
  return *instance;
}

}  // namespace internal
}  // namespace v8
