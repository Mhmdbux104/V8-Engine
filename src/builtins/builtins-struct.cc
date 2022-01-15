// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/js-struct-inl.h"

namespace v8 {
namespace internal {

BUILTIN(SharedStructTypeConstructor) {
  HandleScope scope(isolate);
  static const char method_name[] = "SharedStructType";
  auto* factory = isolate->factory();

  Handle<JSReceiver> field_names_arg;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, field_names_arg,
      Object::ToObject(isolate, args.atOrUndefined(isolate, 1), method_name));

  // Treat field_names_arg as arraylike.
  Handle<Object> raw_length_number;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, raw_length_number,
      Object::GetLengthFromArrayLike(isolate, field_names_arg));
  double length = raw_length_number->Number();

  Handle<DescriptorArray> descriptors = factory->NewDescriptorArray(length, 0);
  MaybeObject any_type = MaybeObject::FromObject(FieldType::Any());

  // Build up the descriptor array.
  for (double i = 0; i < length; ++i) {
    Handle<Object> raw_field_name;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, raw_field_name,
        JSReceiver::GetElement(isolate, field_names_arg, i));
    Handle<Name> field_name;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, field_name,
                                       Object::ToName(isolate, raw_field_name));

    // Shared structs' fields need to be aligned, so make it all tagged.
    PropertyDetails details(PropertyKind::kData, SEALED,
                            PropertyLocation::kField,
                            PropertyConstness::kMutable,
                            Representation::Tagged(), static_cast<int>(i));
    descriptors->Set(InternalIndex(i), *factory->InternalizeName(field_name),
                     any_type, details);
  }
  descriptors->Sort();

  // Recipe for map creation
  // 1. Copy CreateClassPrototype
  // 2. Copy InitClassConstructor
  // 3. Copy InitClassPrototype
  // See CreateStructMap in wasm/module-instantiate.cc

  /*
  in that case you don't even need to do anything for loads
and for writes in the ICs you need to update LookupForWrite and related code
and similar in PropertyAccessInfo
shouldn't be that bad
WriteDataValue I guess in the LookupIterator
  */

  Handle<SharedFunctionInfo> info =
      isolate->factory()->NewSharedFunctionInfoForBuiltin(
          isolate->factory()->empty_string(), Builtin::kSharedStructConstructor,
          FunctionKind::kNormalFunction);
  info->set_internal_formal_parameter_count(JSParameterCount(0));
  info->set_length(0);

  Handle<JSFunction> constructor =
      Factory::JSFunctionBuilder{isolate, info, isolate->native_context()}
          .set_map(isolate->strict_function_map())
          .Build();

  int instance_size;
  int in_object_properties;
  JSFunction::CalculateInstanceSizeHelper(JS_SHARED_STRUCT_TYPE, false, 0,
                                          length, &instance_size,
                                          &in_object_properties);
  Handle<Map> instance_map = factory->NewMap(
      JS_SHARED_STRUCT_TYPE, instance_size, TERMINAL_FAST_ELEMENTS_KIND,
      in_object_properties, AllocationType::kSharedMap);

  instance_map->InitializeDescriptors(isolate, *descriptors);
  instance_map->set_is_extensible(false);

  /*
  Handle<JSObject> prototype = factory->NewJSObject(isolate->object_function());
  JSObject::AddProperty(isolate, prototype, factory->constructor_string(),
                        constructor, DONT_ENUM);
  */

  JSFunction::SetInitialMap(isolate, constructor, instance_map,
                            factory->null_value());

  return *constructor;
}

BUILTIN(SharedStructConstructor) {
  HandleScope scope(isolate);
  auto* factory = isolate->factory();

  Handle<JSObject> instance =
      factory->NewJSObject(args.target(), AllocationType::kSharedOld);

  Handle<Map> instance_map(instance->map(), isolate);
  if (instance_map->HasOutOfObjectProperties()) {
    int num_oob_fields =
        instance_map->NumberOfFields(ConcurrencyMode::kNotConcurrent) -
        instance_map->GetInObjectProperties();
    Handle<PropertyArray> property_array =
        factory->NewPropertyArray(num_oob_fields, AllocationType::kSharedOld);
    /*
    for (int field_index = 0; field_index < num_fields; field_index++) {
      property_array->set(field_index, Smi::FromInt(42));
    }
    */
    instance->SetProperties(*property_array);
  }

  return *instance;
}

}  // namespace internal
}  // namespace v8
