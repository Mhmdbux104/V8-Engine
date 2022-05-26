// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iostream>

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/js-shared-array-inl.h"

namespace v8 {
namespace internal {

constexpr int kMaxJSSharedArraySize = 999;

BUILTIN(SharedArrayConstructor) {
  DCHECK(FLAG_shared_string_table);

  HandleScope scope(isolate);
  auto* factory = isolate->factory();

  size_t length_t = 0;
  args.atOrUndefined(isolate, 1)->ToIntegerIndex(&length_t);
  int length = static_cast<int>(length_t);
  if (length < 0 || length > kMaxJSSharedArraySize) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewRangeError(MessageTemplate::kSharedArraySizeExceeded));
  }

  Handle<FixedArrayBase> storage =
      factory->NewFixedArray(length, AllocationType::kSharedOld);

  Handle<JSSharedArray> instance = Handle<JSSharedArray>::cast(
      factory->NewJSObject(args.target(), AllocationType::kSharedOld));
  instance->set_elements(*storage);
  instance->set_length(Smi::FromInt(length));
  PropertyDetails details(PropertyKind::kData, ALL_ATTRIBUTES_MASK,
                          PropertyLocation::kField, PropertyConstness::kConst,
                          Representation::Tagged(), 0);
  instance->WriteToField(InternalIndex(0), details, Smi::FromInt(length));
  return *instance;
}

}  // namespace internal
}  // namespace v8
