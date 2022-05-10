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

  int instance_size;
  int in_object_properties;
  JSFunction::CalculateInstanceSizeHelper(
      JS_SHARED_ARRAY_TYPE, false, 0, 1, &instance_size, &in_object_properties);
  std::cout << instance_size << "  " << in_object_properties
            << " Instance Size\n";
  Handle<DescriptorArray> descriptors =
      factory->NewDescriptorArray(1, 0, AllocationType::kSharedOld);
  PropertyDetails details(PropertyKind::kData, SEALED,
                          PropertyLocation::kDescriptor,
                          PropertyConstness::kConst, Representation::Smi(), 0);
  descriptors->Set(InternalIndex(0), *factory->length_string(),
                   MaybeObject::FromSmi(Smi::FromInt(length)), details);
  Handle<Map> instance_map = factory->NewMap(
      JS_SHARED_ARRAY_TYPE, instance_size, TERMINAL_FAST_ELEMENTS_KIND,
      in_object_properties, AllocationType::kSharedMap);
  instance_map->InitializeDescriptors(isolate, *descriptors);
  instance_map->set_is_extensible(false);
  instance_map->SetInObjectUnusedPropertyFields(0);
  instance_map->set_constructor_or_back_pointer(*factory->null_value());
  Handle<JSSharedArray> instance = Handle<JSSharedArray>::cast(
      factory->NewJSObjectFromMap(instance_map, AllocationType::kSharedOld));
  // instance->set_map(*instance_map, kReleaseStore);
  instance->set_elements(*storage);
  instance->set_length(Smi::FromInt(length));
  return *instance;
}

}  // namespace internal
}  // namespace v8
