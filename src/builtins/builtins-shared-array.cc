// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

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
      factory->NewJSObjectWithNullProto(AllocationType::kSharedOld));
  int instance_size;
  int in_object_properties;
  JSFunction::CalculateInstanceSizeHelper(
      JS_SHARED_ARRAY_TYPE, false, 0, 0, &instance_size, &in_object_properties);
  Handle<DescriptorArray> descriptors =
      factory->NewDescriptorArray(1, 0, AllocationType::kSharedOld);
  Descriptor desc = Descriptor::AccessorConstant(
      factory->length_string(), factory->shared_array_length_accessor(),
      PropertyAttributes::ALL_ATTRIBUTES_MASK);
  descriptors->Set(InternalIndex(0), &desc);
  Handle<Map> instance_map = factory->NewMap(
      JS_SHARED_ARRAY_TYPE, instance_size, LAST_SHARED_ARRAY_ELEMENTS_KIND,
      in_object_properties, AllocationType::kSharedMap);
  instance_map->InitializeDescriptors(isolate, *descriptors);
  instance_map->set_is_extensible(false);
  instance_map->SetInObjectUnusedPropertyFields(0);
  instance->set_map(*instance_map, kReleaseStore);
  instance->set_elements(*storage);
  instance->set_length(Smi::FromInt(length));
  return *instance;
}

}  // namespace internal
}  // namespace v8
