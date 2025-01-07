// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdlib.h>

#include <limits>

#include "src/builtins/accessors.h"
#include "src/builtins/builtins-decorators.h"
#include "src/common/globals.h"
#include "src/common/message-template.h"
#include "src/execution/arguments-inl.h"
#include "src/execution/isolate-inl.h"
#include "src/logging/log.h"
#include "src/objects/hash-table-inl.h"
#include "src/objects/literal-objects-inl.h"
#include "src/objects/lookup-inl.h"
#include "src/objects/smi.h"
#include "src/runtime/runtime.h"

namespace v8 {
namespace internal {


RUNTIME_FUNCTION(Runtime_ThrowUnsupportedSuperError) {
  HandleScope scope(isolate);
  DCHECK_EQ(0, args.length());
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewReferenceError(MessageTemplate::kUnsupportedSuper));
}


RUNTIME_FUNCTION(Runtime_ThrowConstructorNonCallableError) {
  HandleScope scope(isolate);
  DCHECK_EQ(1, args.length());
  DirectHandle<JSFunction> constructor = args.at<JSFunction>(0);
  DirectHandle<String> name(constructor->shared()->Name(), isolate);

  DirectHandle<Context> context(constructor->native_context(), isolate);
  DCHECK(IsNativeContext(*context));
  DirectHandle<JSFunction> realm_type_error_function(
      Cast<JSFunction>(context->get(Context::TYPE_ERROR_FUNCTION_INDEX)),
      isolate);
  if (name->length() == 0) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewError(realm_type_error_function,
                          MessageTemplate::kAnonymousConstructorNonCallable));
  }
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewError(realm_type_error_function,
                        MessageTemplate::kConstructorNonCallable, name));
}


RUNTIME_FUNCTION(Runtime_ThrowStaticPrototypeError) {
  HandleScope scope(isolate);
  DCHECK_EQ(0, args.length());
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewTypeError(MessageTemplate::kStaticPrototype));
}

RUNTIME_FUNCTION(Runtime_ThrowSuperAlreadyCalledError) {
  HandleScope scope(isolate);
  DCHECK_EQ(0, args.length());
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewReferenceError(MessageTemplate::kSuperAlreadyCalled));
}

RUNTIME_FUNCTION(Runtime_ThrowSuperNotCalled) {
  HandleScope scope(isolate);
  DCHECK_EQ(0, args.length());
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewReferenceError(MessageTemplate::kSuperNotCalled));
}

namespace {

Tagged<Object> ThrowNotSuperConstructor(Isolate* isolate,
                                        DirectHandle<Object> constructor,
                                        DirectHandle<JSFunction> function) {
  DirectHandle<String> super_name;
  if (IsJSFunction(*constructor)) {
    super_name =
        direct_handle(Cast<JSFunction>(constructor)->shared()->Name(), isolate);
  } else if (IsOddball(*constructor)) {
    DCHECK(IsNull(*constructor, isolate));
    super_name = isolate->factory()->null_string();
  } else {
    super_name = Object::NoSideEffectsToString(isolate, constructor);
  }
  // null constructor
  if (super_name->length() == 0) {
    super_name = isolate->factory()->null_string();
  }
  Handle<String> function_name(function->shared()->Name(), isolate);
  // anonymous class
  if (function_name->length() == 0) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate,
        NewTypeError(MessageTemplate::kNotSuperConstructorAnonymousClass,
                     super_name));
  }
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewTypeError(MessageTemplate::kNotSuperConstructor, super_name,
                            function_name));
}

}  // namespace

RUNTIME_FUNCTION(Runtime_ThrowNotSuperConstructor) {
  HandleScope scope(isolate);
  DCHECK_EQ(2, args.length());
  DirectHandle<Object> constructor = args.at(0);
  DirectHandle<JSFunction> function = args.at<JSFunction>(1);
  return ThrowNotSuperConstructor(isolate, constructor, function);
}

namespace {

template <typename Dictionary>
Handle<Name> KeyToName(Isolate* isolate, Handle<Object> key) {
  static_assert((std::is_same_v<Dictionary, SwissNameDictionary> ||
                 std::is_same_v<Dictionary, NameDictionary>));
  DCHECK(IsName(*key));
  return Cast<Name>(key);
}

template <>
Handle<Name> KeyToName<NumberDictionary>(Isolate* isolate, Handle<Object> key) {
  DCHECK(IsNumber(*key));
  return isolate->factory()->NumberToString(key);
}

// Gets |index|'th argument which may be a class constructor object, a class
// prototype object or a class method. In the latter case the following
// post-processing may be required:
// 1) set method's name to a concatenation of |name_prefix| and |key| if the
//    method's shared function info indicates that method does not have a
//    shared name.
template <typename Dictionary>
MaybeHandle<Object> GetMethodAndSetName(Isolate* isolate,
                                        RuntimeArguments& args,
                                        Tagged<Smi> index,
                                        DirectHandle<String> name_prefix,
                                        Handle<Object> key) {
  int int_index = index.value();

  // Class constructor and prototype values do not require post processing.
  if (int_index < ClassBoilerplate::kFirstDynamicArgumentIndex) {
    return args.at<Object>(int_index);
  }

  Handle<JSFunction> method = args.at<JSFunction>(int_index);

  if (!method->shared()->HasSharedName()) {
    // TODO(ishell): method does not have a shared name at this point only if
    // the key is a computed property name. However, the bytecode generator
    // explicitly generates ToName bytecodes to ensure that the computed
    // property name is properly converted to Name. So, we can actually be smart
    // here and avoid converting Smi keys back to Name.
    Handle<Name> name = KeyToName<Dictionary>(isolate, key);
    if (!JSFunction::SetName(method, name, name_prefix)) {
      return MaybeHandle<Object>();
    }
  }
  return method;
}

// Gets |index|'th argument which may be a class constructor object, a class
// prototype object or a class method.
// This is a simplified version of GetMethodAndSetName()
// function above that is used when it's guaranteed that the method has
// shared name.
Tagged<Object> GetMethodWithSharedName(Isolate* isolate, RuntimeArguments& args,
                                       Tagged<Object> index) {
  DisallowGarbageCollection no_gc;
  int int_index = Smi::ToInt(index);

  // Class constructor and prototype values do not require post processing.
  if (int_index < ClassBoilerplate::kFirstDynamicArgumentIndex) {
    return args[int_index];
  }

  DirectHandle<JSFunction> method = args.at<JSFunction>(int_index);
  DCHECK(method->shared()->HasSharedName());
  return *method;
}

template <typename Dictionary>
Handle<Dictionary> ShallowCopyDictionaryTemplate(
    Isolate* isolate, Handle<Dictionary> dictionary_template) {
  Handle<Dictionary> dictionary =
      Dictionary::ShallowCopy(isolate, dictionary_template);
  // Clone all AccessorPairs in the dictionary.
  for (InternalIndex i : dictionary->IterateEntries()) {
    Tagged<Object> value = dictionary->ValueAt(i);
    if (IsAccessorPair(value)) {
      DirectHandle<AccessorPair> pair(Cast<AccessorPair>(value), isolate);
      pair = AccessorPair::Copy(isolate, pair);
      dictionary->ValueAtPut(i, *pair);
    }
  }
  return dictionary;
}

template <typename Dictionary>
bool SubstituteValues(Isolate* isolate, Handle<Dictionary> dictionary,
                      RuntimeArguments& args) {
  // Replace all indices with proper methods.
  ReadOnlyRoots roots(isolate);
  for (InternalIndex i : dictionary->IterateEntries()) {
    Tagged<Object> maybe_key = dictionary->KeyAt(i);
    if (!Dictionary::IsKey(roots, maybe_key)) continue;
    Handle<Object> key(maybe_key, isolate);
    Handle<Object> value(dictionary->ValueAt(i), isolate);
    if (IsAccessorPair(*value)) {
      auto pair = Cast<AccessorPair>(value);
      Tagged<Object> tmp = pair->getter();
      if (IsSmi(tmp)) {
        DirectHandle<Object> result;
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, result,
            GetMethodAndSetName<Dictionary>(isolate, args, Cast<Smi>(tmp),
                                            isolate->factory()->get_string(),
                                            key),
            false);
        pair->set_getter(*result);
      }
      tmp = pair->setter();
      if (IsSmi(tmp)) {
        DirectHandle<Object> result;
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, result,
            GetMethodAndSetName<Dictionary>(isolate, args, Cast<Smi>(tmp),
                                            isolate->factory()->set_string(),
                                            key),
            false);
        pair->set_setter(*result);
      }
    } else if (IsSmi(*value)) {
      DirectHandle<Object> result;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, result,
          GetMethodAndSetName<Dictionary>(isolate, args, Cast<Smi>(*value),
                                          isolate->factory()->empty_string(),
                                          key),
          false);
      dictionary->ValueAtPut(i, *result);
    }
  }
  return true;
}

template <typename Dictionary>
void UpdateProtectors(Isolate* isolate, DirectHandle<JSObject> receiver,
                      DirectHandle<Dictionary> properties_dictionary) {
  ReadOnlyRoots roots(isolate);
  for (InternalIndex i : properties_dictionary->IterateEntries()) {
    Tagged<Object> maybe_key = properties_dictionary->KeyAt(i);
    if (!Dictionary::IsKey(roots, maybe_key)) continue;
    DirectHandle<Name> name(Cast<Name>(maybe_key), isolate);
    LookupIterator::UpdateProtector(isolate, receiver, name);
  }
}

void UpdateProtectors(Isolate* isolate, DirectHandle<JSObject> receiver,
                      DirectHandle<DescriptorArray> properties_template) {
  int nof_descriptors = properties_template->number_of_descriptors();
  for (InternalIndex i : InternalIndex::Range(nof_descriptors)) {
    DirectHandle<Name> name(properties_template->GetKey(i), isolate);
    LookupIterator::UpdateProtector(isolate, receiver, name);
  }
}

bool AddDescriptorsByTemplate(
    Isolate* isolate, DirectHandle<Map> map,
    DirectHandle<DescriptorArray> descriptors_template,
    Handle<NumberDictionary> elements_dictionary_template,
    DirectHandle<JSObject> receiver, RuntimeArguments& args) {
  int nof_descriptors = descriptors_template->number_of_descriptors();

  DirectHandle<DescriptorArray> descriptors =
      DescriptorArray::Allocate(isolate, nof_descriptors, 0);

  Handle<NumberDictionary> elements_dictionary =
      *elements_dictionary_template ==
              ReadOnlyRoots(isolate).empty_slow_element_dictionary()
          ? elements_dictionary_template
          : ShallowCopyDictionaryTemplate(isolate,
                                          elements_dictionary_template);

  // Count the number of properties that must be in the instance and
  // create the property array to hold the constants.
  int count = 0;
  for (InternalIndex i : InternalIndex::Range(nof_descriptors)) {
    PropertyDetails details = descriptors_template->GetDetails(i);
    if (details.location() == PropertyLocation::kDescriptor &&
        details.kind() == PropertyKind::kData) {
      count++;
    }
  }
  DirectHandle<PropertyArray> property_array =
      isolate->factory()->NewPropertyArray(count);

  // Read values from |descriptors_template| and store possibly post-processed
  // values into "instantiated" |descriptors| array.
  int field_index = 0;
  for (InternalIndex i : InternalIndex::Range(nof_descriptors)) {
    Tagged<Object> value = descriptors_template->GetStrongValue(i);
    if (IsAccessorPair(value)) {
      DirectHandle<AccessorPair> pair = AccessorPair::Copy(
          isolate, direct_handle(Cast<AccessorPair>(value), isolate));
      value = *pair;
    }
    DisallowGarbageCollection no_gc;
    Tagged<Name> name = descriptors_template->GetKey(i);
    // TODO(v8:5799): consider adding a ClassBoilerplate flag
    // "has_interesting_properties".
    if (name->IsInteresting(isolate)) {
      map->set_may_have_interesting_properties(true);
    }
    DCHECK(IsUniqueName(name));
    PropertyDetails details = descriptors_template->GetDetails(i);
    if (details.location() == PropertyLocation::kDescriptor) {
      if (details.kind() == PropertyKind::kData) {
        if (IsSmi(value)) {
          value = GetMethodWithSharedName(isolate, args, value);
        }
        details = details.CopyWithRepresentation(
            Object::OptimalRepresentation(value, isolate));
      } else {
        DCHECK_EQ(PropertyKind::kAccessor, details.kind());
        if (IsAccessorPair(value)) {
          Tagged<AccessorPair> pair = Cast<AccessorPair>(value);
          Tagged<Object> tmp = pair->getter();
          if (IsSmi(tmp)) {
            pair->set_getter(GetMethodWithSharedName(isolate, args, tmp));
          }
          tmp = pair->setter();
          if (IsSmi(tmp)) {
            pair->set_setter(GetMethodWithSharedName(isolate, args, tmp));
          }
        }
      }
    } else {
      UNREACHABLE();
    }
    DCHECK(Object::FitsRepresentation(value, details.representation()));
    if (details.location() == PropertyLocation::kDescriptor &&
        details.kind() == PropertyKind::kData) {
      details =
          PropertyDetails(details.kind(), details.attributes(),
                          PropertyLocation::kField, PropertyConstness::kConst,
                          details.representation(), field_index)
              .set_pointer(details.pointer());

      property_array->set(field_index, value);
      field_index++;
      descriptors->Set(i, name, FieldType::Any(), details);
    } else {
      descriptors->Set(i, name, value, details);
    }
  }

  UpdateProtectors(isolate, receiver, descriptors_template);

  map->InitializeDescriptors(isolate, *descriptors);
  if (elements_dictionary->NumberOfElements() > 0) {
    if (!SubstituteValues<NumberDictionary>(isolate, elements_dictionary,
                                            args)) {
      return false;
    }
    map->set_elements_kind(DICTIONARY_ELEMENTS);
  }

  // Atomically commit the changes.
  receiver->set_map(isolate, *map, kReleaseStore);
  if (elements_dictionary->NumberOfElements() > 0) {
    receiver->set_elements(*elements_dictionary);
  }
  if (property_array->length() > 0) {
    receiver->SetProperties(*property_array);
  }
  return true;
}

// TODO(v8:7569): This is a workaround for the Handle vs MaybeHandle difference
// in the return types of the different Add functions:
// OrderedNameDictionary::Add returns MaybeHandle, NameDictionary::Add returns
// Handle.
template <typename T>
Handle<T> ToHandle(Handle<T> h) {
  return h;
}
template <typename T>
Handle<T> ToHandle(MaybeHandle<T> h) {
  return h.ToHandleChecked();
}

template <typename Dictionary>
bool AddDescriptorsByTemplate(
    Isolate* isolate, DirectHandle<Map> map,
    Handle<Dictionary> properties_dictionary_template,
    Handle<NumberDictionary> elements_dictionary_template,
    DirectHandle<FixedArray> computed_properties,
    DirectHandle<JSObject> receiver, RuntimeArguments& args) {
  int computed_properties_length = computed_properties->length();

  // Shallow-copy properties template.
  Handle<Dictionary> properties_dictionary =
      ShallowCopyDictionaryTemplate(isolate, properties_dictionary_template);
  Handle<NumberDictionary> elements_dictionary =
      ShallowCopyDictionaryTemplate(isolate, elements_dictionary_template);

  using ValueKind = ClassBoilerplate::ValueKind;
  using ComputedEntryFlags = ClassBoilerplate::ComputedEntryFlags;

  // Merge computed properties with properties and elements dictionary
  // templates.
  int i = 0;
  while (i < computed_properties_length) {
    int flags = Smi::ToInt(computed_properties->get(i++));

    ValueKind value_kind = ComputedEntryFlags::ValueKindBits::decode(flags);
    int key_index = ComputedEntryFlags::KeyIndexBits::decode(flags);
    Tagged<Smi> value = Smi::FromInt(key_index + 1);  // Value follows name.

    Handle<Object> key = args.at(key_index);
    DCHECK(IsName(*key));
    uint32_t element;
    Handle<Name> name = Cast<Name>(key);
    if (name->AsArrayIndex(&element)) {
      ClassBoilerplate::AddToElementsTemplate(
          isolate, elements_dictionary, element, key_index, value_kind, value);

    } else {
      name = isolate->factory()->InternalizeName(name);
      ClassBoilerplate::AddToPropertiesTemplate(
          isolate, properties_dictionary, name, key_index, value_kind, value);
      if (name->IsInteresting(isolate)) {
        // TODO(pthier): Add flags to swiss dictionaries.
        if constexpr (!V8_ENABLE_SWISS_NAME_DICTIONARY_BOOL) {
          properties_dictionary->set_may_have_interesting_properties(true);
        }
      }
    }
  }

  // Replace all indices with proper methods.
  if (!SubstituteValues<Dictionary>(isolate, properties_dictionary, args)) {
    return false;
  }

  UpdateProtectors(isolate, receiver,
                   DirectHandle<Dictionary>(properties_dictionary));

  if (elements_dictionary->NumberOfElements() > 0) {
    if (!SubstituteValues<NumberDictionary>(isolate, elements_dictionary,
                                            args)) {
      return false;
    }
    map->set_elements_kind(DICTIONARY_ELEMENTS);
  }

  // Atomically commit the changes.
  receiver->set_map(isolate, *map, kReleaseStore);
  receiver->set_raw_properties_or_hash(*properties_dictionary, kRelaxedStore);
  if (elements_dictionary->NumberOfElements() > 0) {
    receiver->set_elements(*elements_dictionary);
  }
  return true;
}

Handle<JSObject> CreateClassPrototype(Isolate* isolate) {
  // For constant tracking we want to avoid the hassle of handling
  // in-object properties, so create a map with no in-object
  // properties.

  // TODO(ishell) Support caching of zero in-object properties map
  // by ObjectLiteralMapFromCache().
  DirectHandle<Map> map = Map::Create(isolate, 0);
  return isolate->factory()->NewJSObjectFromMap(map);
}

bool InitClassPrototype(Isolate* isolate,
                        DirectHandle<ClassBoilerplate> class_boilerplate,
                        DirectHandle<JSObject> prototype,
                        DirectHandle<JSPrototype> prototype_parent,
                        DirectHandle<JSFunction> constructor,
                        RuntimeArguments& args) {
  DirectHandle<Map> map(prototype->map(), isolate);
  map = Map::CopyDropDescriptors(isolate, map);
  map->set_is_prototype_map(true);
  Map::SetPrototype(isolate, map, prototype_parent);
  isolate->UpdateProtectorsOnSetPrototype(prototype, prototype_parent);
  constructor->set_prototype_or_initial_map(*prototype, kReleaseStore);
  map->SetConstructor(*constructor);
  DirectHandle<FixedArray> computed_properties(
      class_boilerplate->instance_computed_properties(), isolate);
  Handle<NumberDictionary> elements_dictionary_template(
      Cast<NumberDictionary>(class_boilerplate->instance_elements_template()),
      isolate);

  Handle<Object> properties_template(
      class_boilerplate->instance_properties_template(), isolate);

  if (IsDescriptorArray(*properties_template)) {
    auto descriptors_template = Cast<DescriptorArray>(properties_template);

    // The size of the prototype object is known at this point.
    // So we can create it now and then add the rest instance methods to the
    // map.
    return AddDescriptorsByTemplate(isolate, map, descriptors_template,
                                    elements_dictionary_template, prototype,
                                    args);
  } else {
    map->set_is_dictionary_map(true);
    map->set_is_migration_target(false);
    map->set_may_have_interesting_properties(true);
    map->set_construction_counter(Map::kNoSlackTracking);

    auto properties_dictionary_template =
        Cast<PropertyDictionary>(properties_template);
    return AddDescriptorsByTemplate(
        isolate, map, properties_dictionary_template,
        elements_dictionary_template, computed_properties, prototype, args);
  }
}

bool InitClassConstructor(Isolate* isolate,
                          DirectHandle<ClassBoilerplate> class_boilerplate,
                          DirectHandle<JSPrototype> constructor_parent,
                          DirectHandle<JSFunction> constructor,
                          RuntimeArguments& args) {
  DirectHandle<Map> map(constructor->map(), isolate);
  map = Map::CopyDropDescriptors(isolate, map);
  DCHECK(map->is_prototype_map());

  if (!constructor_parent.is_null()) {
    // Set map's prototype without enabling prototype setup mode for superclass
    // because it does not make sense.
    Map::SetPrototype(isolate, map, constructor_parent, false);
    // Ensure that setup mode will never be enabled for superclass.
    JSObject::MakePrototypesFast(constructor_parent, kStartAtReceiver, isolate);
  }

  Handle<NumberDictionary> elements_dictionary_template(
      Cast<NumberDictionary>(class_boilerplate->static_elements_template()),
      isolate);
  DirectHandle<FixedArray> computed_properties(
      class_boilerplate->static_computed_properties(), isolate);

  Handle<Object> properties_template(
      class_boilerplate->static_properties_template(), isolate);

  if (IsDescriptorArray(*properties_template)) {
    auto descriptors_template = Cast<DescriptorArray>(properties_template);

    return AddDescriptorsByTemplate(isolate, map, descriptors_template,
                                    elements_dictionary_template, constructor,
                                    args);
  } else {
    map->set_is_dictionary_map(true);
    map->InitializeDescriptors(isolate,
                               ReadOnlyRoots(isolate).empty_descriptor_array());
    map->set_is_migration_target(false);
    map->set_may_have_interesting_properties(true);
    map->set_construction_counter(Map::kNoSlackTracking);

    if constexpr (V8_ENABLE_SWISS_NAME_DICTIONARY_BOOL) {
      auto properties_dictionary_template =
          Cast<SwissNameDictionary>(properties_template);

      return AddDescriptorsByTemplate(
          isolate, map, properties_dictionary_template,
          elements_dictionary_template, computed_properties, constructor, args);
    } else {
      auto properties_dictionary_template =
          Cast<NameDictionary>(properties_template);
      return AddDescriptorsByTemplate(
          isolate, map, properties_dictionary_template,
          elements_dictionary_template, computed_properties, constructor, args);
    }
  }
}

MaybeHandle<Object> DefineClass(
    Isolate* isolate, DirectHandle<ClassBoilerplate> class_boilerplate,
    DirectHandle<Object> super_class, DirectHandle<JSFunction> constructor,
    RuntimeArguments& args) {
  DirectHandle<JSPrototype> prototype_parent;
  DirectHandle<JSPrototype> constructor_parent;

  if (IsTheHole(*super_class, isolate)) {
    prototype_parent = isolate->initial_object_prototype();
  } else {
    if (IsNull(*super_class, isolate)) {
      prototype_parent = isolate->factory()->null_value();
    } else if (IsConstructor(*super_class)) {
      DCHECK(!IsJSFunction(*super_class) ||
             !IsResumableFunction(
                 Cast<JSFunction>(super_class)->shared()->kind()));
      DirectHandle<Object> maybe_prototype_parent;
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, maybe_prototype_parent,
          Runtime::GetObjectProperty(isolate, Cast<JSAny>(super_class),
                                     isolate->factory()->prototype_string()));
      if (!TryCast(maybe_prototype_parent, &prototype_parent)) {
        THROW_NEW_ERROR(
            isolate, NewTypeError(MessageTemplate::kPrototypeParentNotAnObject,
                                  maybe_prototype_parent));
      }
      // Create new handle to avoid |constructor_parent| corruption because of
      // |super_class| handle value overwriting via storing to
      // args[ClassBoilerplate::kPrototypeArgumentIndex] below.
      constructor_parent =
          direct_handle(Cast<JSPrototype>(*super_class), isolate);
    } else {
      THROW_NEW_ERROR(isolate,
                      NewTypeError(MessageTemplate::kExtendsValueNotConstructor,
                                   super_class));
    }
  }

  Handle<JSObject> prototype = CreateClassPrototype(isolate);
  DCHECK_EQ(*constructor, args[ClassBoilerplate::kConstructorArgumentIndex]);
  // Temporarily change ClassBoilerplate::kPrototypeArgumentIndex for the
  // subsequent calls, but use a scope to make sure to change it back before
  // returning, to not corrupt the caller's argument frame (in particular, for
  // the interpreter, to not clobber the register frame).
  RuntimeArguments::ChangeValueScope set_prototype_value_scope(
      isolate, &args, ClassBoilerplate::kPrototypeArgumentIndex, *prototype);

  if (!InitClassConstructor(isolate, class_boilerplate, constructor_parent,
                            constructor, args) ||
      !InitClassPrototype(isolate, class_boilerplate, prototype,
                          prototype_parent, constructor, args)) {
    DCHECK(isolate->has_exception());
    return MaybeHandle<Object>();
  }
  if (v8_flags.log_maps) {
    DirectHandle<Map> empty_map;
    LOG(isolate,
        MapEvent("InitialMap", empty_map,
                 direct_handle(constructor->map(), isolate),
                 "init class constructor",
                 SharedFunctionInfo::DebugName(
                     isolate, direct_handle(constructor->shared(), isolate))));
    LOG(isolate, MapEvent("InitialMap", empty_map,
                          direct_handle(prototype->map(), isolate),
                          "init class prototype"));
  }

  return prototype;
}

// Run a single decorator and update the value of `extra_initializers` in-place.
MaybeHandle<Object> RunNonAutoAccessorDecorator(
    Isolate* isolate, Handle<Object> decorator, DirectHandle<Object> value,
    Handle<JSFunction> add_initializer_function,
    Handle<JSObject> decorator_context_object,
    DirectHandle<ArrayList>* extra_initializers) {
  if (!IsCallable(*decorator)) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kDecoratorNonCallable, decorator));
  }

  DirectHandle<Object> args[2] = {value, decorator_context_object};

  Handle<Object> decorator_result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, decorator_result,
      Execution::Call(isolate, decorator, decorator, base::VectorOf(args)));

  if (!IsCallable(*decorator_result) && !IsUndefined(*decorator_result)) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(
            MessageTemplate::kDecoratorReturnValueNonCallableOrUndefined,
            decorator_result));
  }

  *extra_initializers =
      direct_handle(Cast<ArrayList>(add_initializer_function->context()->get(
                        DecoratorsBuiltins::ExtraInitializersContextSlots::
                            kInitializersListContextSlot)),
                    isolate);
  // Set decorationState.[[Finished]] to true.
  add_initializer_function->set_context(*isolate->native_context(),
                                        kReleaseStore);

  return decorator_result;
}

MaybeHandle<Object> RunAutoAccessorDecorator(
    Isolate* isolate, Handle<Object> decorator,
    Handle<JSFunction> add_initializer_function,
    Handle<JSObject> decorator_context_object, Handle<Object>* getter,
    Handle<Object>* setter, Handle<ArrayList>* initializers,
    DirectHandle<ArrayList>* extra_initializers,
    bool* getter_access_contexts_need_update,
    bool* setter_access_contexts_need_update) {
  Factory* factory = isolate->factory();
  if (!IsCallable(*decorator)) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kDecoratorNonCallable, decorator));
  }
  Handle<JSDecoratorAutoAccessorValue> value =
      factory->NewJSDecoratorAutoAccessorValue(*getter, *setter);
  DirectHandle<Object> args[2] = {value, decorator_context_object};

  DirectHandle<Object> decorator_result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, decorator_result,
      Execution::Call(isolate, decorator, decorator, base::VectorOf(args)));

  *extra_initializers =
      direct_handle(Cast<ArrayList>(add_initializer_function->context()->get(
                        DecoratorsBuiltins::ExtraInitializersContextSlots::
                            kInitializersListContextSlot)),
                    isolate);
  // Set decorationState.[[Finished]] to true.
  add_initializer_function->set_context(*isolate->native_context(),
                                        kReleaseStore);
  if (IsUndefined(*decorator_result)) {
    return factory->undefined_value();
  }

  MaybeHandle<Object> maybe_new_get = Object::GetProperty(
      isolate, Cast<JSAny>(decorator_result), factory->get_string());
  if (!maybe_new_get.is_null()) {
    Handle<Object> new_get = maybe_new_get.ToHandleChecked();
    if (!IsCallable(*new_get) && !IsUndefined(*new_get)) {
      THROW_NEW_ERROR(
          isolate, NewTypeError(MessageTemplate::kCalledNonCallable, new_get));
    }
    if (IsCallable(*new_get)) {
      *getter = new_get;
      if (getter_access_contexts_need_update != nullptr) {
        *getter_access_contexts_need_update = true;
      }
    }
  }

  MaybeHandle<Object> maybe_new_set = Object::GetProperty(
      isolate, Cast<JSAny>(decorator_result), factory->set_string());
  if (!maybe_new_set.is_null()) {
    Handle<Object> new_set = maybe_new_set.ToHandleChecked();
    if (!IsCallable(*new_set) && !IsUndefined(*new_set)) {
      THROW_NEW_ERROR(
          isolate, NewTypeError(MessageTemplate::kCalledNonCallable, new_set));
    }
    if (IsCallable(*new_set)) {
      *setter = new_set;
      if (setter_access_contexts_need_update != nullptr) {
        *setter_access_contexts_need_update = true;
      }
    }
  }
  MaybeHandle<Object> maybe_initializer = Object::GetProperty(
      isolate, Cast<JSAny>(decorator_result), factory->init_string());
  if (!maybe_initializer.is_null()) {
    Handle<Object> initializer = maybe_initializer.ToHandleChecked();
    if (!IsCallable(*initializer) && !IsUndefined(*initializer)) {
      THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kCalledNonCallable,
                                            initializer));
    }
    if (IsCallable(*initializer)) {
      *initializers = ArrayList::Add(isolate, *initializers, initializer);
    }
  }
  return factory->undefined_value();
}

MaybeHandle<Object> RunExtraInitializers(
    Isolate* isolate, Handle<Object> receiver,
    DirectHandle<ArrayList> extra_initializers) {
  int length = extra_initializers->length();
  for (int i = 0; i < length; i++) {
    Handle<Object> initializer(extra_initializers->get(i), isolate);
    if (!IsCallable(*initializer)) {
      THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kCalledNonCallable,
                                            initializer));
    }
    RETURN_ON_EXCEPTION(isolate,
                        Execution::Call(isolate, initializer, receiver, {}));
  }
  return isolate->factory()->undefined_value();
}

Handle<JSObject> NewPublicMethodOrAccessorAccessObject(
    Isolate* isolate, DirectHandle<String> name, DirectHandle<String> kind) {
  Factory* factory = isolate->factory();
  if (kind->Equals(*factory->setter_string())) {
    return factory->NewJSDecoratorPublicSetterAccessObject(name);
  }
  return factory->NewJSDecoratorPublicMethodAccessObject(name);
}

Handle<Context> NewDecoratorPrivateMethodOrAccessorAccessContext(
    Isolate* isolate, Handle<Object> brand_or_receiver, Handle<Object> method) {
  Handle<Context> decorator_access_context =
      isolate->factory()->NewBuiltinContext(
          isolate->native_context(),
          DecoratorsBuiltins::kDecoratorPrivateAccessContextLength);
  decorator_access_context->set(DecoratorsBuiltins::kPrivateCheckContextSlot,
                                *brand_or_receiver);
  decorator_access_context->set(DecoratorsBuiltins::kPrivateFunctionContextSlot,
                                *method);
  return decorator_access_context;
}

Handle<JSObject> NewPrivateMethodOrAccessorAccessObject(
    Isolate* isolate, Handle<Context> decorator_access_context,
    DirectHandle<String> kind) {
  Factory* factory = isolate->factory();
  if (kind->Equals(*factory->method_string())) {
    return factory->NewJSDecoratorPrivateMethodAccessObject(
        decorator_access_context);
  }
  if (kind->Equals(*factory->getter_string())) {
    return factory->NewJSDecoratorPrivateGetterAccessObject(
        decorator_access_context);
  }
  return factory->NewJSDecoratorPrivateSetterAccessObject(
      decorator_access_context);
}

}  // namespace

RUNTIME_FUNCTION(Runtime_DefineClass) {
  HandleScope scope(isolate);
  DCHECK_LE(ClassBoilerplate::kFirstDynamicArgumentIndex, args.length());
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(0);
  DirectHandle<JSFunction> constructor = args.at<JSFunction>(1);
  DirectHandle<Object> super_class = args.at(2);
  DCHECK_EQ(class_boilerplate->arguments_count(), args.length());

  RETURN_RESULT_OR_FAILURE(
      isolate,
      DefineClass(isolate, class_boilerplate, super_class, constructor, args));
}

RUNTIME_FUNCTION(Runtime_RunStaticMethodExtraInitializers) {
  HandleScope scope(isolate);
  Handle<Object> constructor = args.at<Object>(0);
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(1);
  DirectHandle<DecoratorDataAddendum> decorator_data_addendum(
      Cast<DecoratorDataAddendum>(class_boilerplate->decorator_data_addendum()),
      isolate);
  DirectHandle<ArrayList> extra_static_initializers(
      decorator_data_addendum->extra_static_initializers(), isolate);
  RETURN_FAILURE_ON_EXCEPTION(
      isolate,
      RunExtraInitializers(isolate, constructor, extra_static_initializers));
  return ReadOnlyRoots(isolate).undefined_value();
}

RUNTIME_FUNCTION(Runtime_RunInstanceMethodExtraInitializers) {
  HandleScope scope(isolate);
  Handle<Object> receiver = args.at<Object>(0);
  DirectHandle<ArrayList> extra_initializers = args.at<ArrayList>(1);
  RETURN_FAILURE_ON_EXCEPTION(
      isolate, RunExtraInitializers(isolate, receiver, extra_initializers));
  return ReadOnlyRoots(isolate).undefined_value();
}

RUNTIME_FUNCTION(Runtime_RunExtraInitializers) {
  HandleScope scope(isolate);
  Handle<Object> constructor = args.at<Object>(0);
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(1);
  DirectHandle<DecoratorDataAddendum> decorator_data_addendum(
      Cast<DecoratorDataAddendum>(class_boilerplate->decorator_data_addendum()),
      isolate);
  DirectHandle<ArrayList> extra_class_initializers(
      decorator_data_addendum->extra_class_initializers(), isolate);
  RETURN_FAILURE_ON_EXCEPTION(
      isolate,
      RunExtraInitializers(isolate, constructor, extra_class_initializers));
  return ReadOnlyRoots(isolate).undefined_value();
}

RUNTIME_FUNCTION(Runtime_RunDecoratorFieldOrAutoAccessorInitializers) {
  HandleScope scope(isolate);
  Handle<Object> receiver = args.at<Object>(0);
  DirectHandle<ArrayList> initializers =
      Cast<ArrayList>(direct_handle(args.at<Tuple2>(1)->value1(), isolate));
  Handle<Object> initial_value = args.at<Object>(2);
  int length = initializers->length();
  for (int i = 0; i < length; i++) {
    Handle<Object> initializer(initializers->get(i), isolate);
    DirectHandle<Object> initializer_args[1] = {initial_value};
    DCHECK(IsCallable(*initializer));
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, initial_value,
        Execution::Call(isolate, initializer, receiver,
                        base::VectorOf(initializer_args)));
  }
  return *initial_value;
}

RUNTIME_FUNCTION(Runtime_RunDecoratorFieldOrAutoAccessorExtraInitializers) {
  HandleScope scope(isolate);
  Handle<Object> receiver = args.at<Object>(0);
  DirectHandle<ArrayList> extra_initializers =
      Cast<ArrayList>(direct_handle(args.at<Tuple2>(1)->value2(), isolate));
  int length = extra_initializers->length();
  for (int i = 0; i < length; i++) {
    Handle<Object> extra_initializer(extra_initializers->get(i), isolate);
    DCHECK(IsCallable(*extra_initializer));
    RETURN_FAILURE_ON_EXCEPTION(
        isolate, Execution::Call(isolate, extra_initializer, receiver, {}));
  }
  return ReadOnlyRoots(isolate).undefined_value();
}

RUNTIME_FUNCTION(Runtime_ApplyDecoratorsToClassDefinition) {
  HandleScope scope(isolate);
  Factory* factory = isolate->factory();
  DirectHandle<Object> constructor = args.at<Object>(0);
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(1);
  Handle<String> class_name =
      JSFunction::GetName(isolate, Cast<JSFunction>(constructor));
  DirectHandle<DecoratorDataAddendum> decorator_data_addendum(
      Cast<DecoratorDataAddendum>(class_boilerplate->decorator_data_addendum()),
      isolate);
  DirectHandle<ArrayList> extra_class_initializers(
      decorator_data_addendum->extra_class_initializers(), isolate);

  int length = args.length();
  for (int i = 2; i < length; i++) {
    Handle<JSFunction> add_initializer_function =
        factory->NewDecoratorAddInitializerFunction(isolate,
                                                    extra_class_initializers);
    Handle<JSObject> decorator_context_object =
        factory->NewJSClassDecoratorContextObject(class_name,
                                                  add_initializer_function);

    Handle<Object> new_constructor;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, new_constructor,
        RunNonAutoAccessorDecorator(
            isolate, args.at<Object>(i), constructor, add_initializer_function,
            decorator_context_object, &extra_class_initializers));

    if (IsCallable(*new_constructor)) {
      constructor = new_constructor;
    }
  }

  decorator_data_addendum->set_extra_class_initializers(
      *extra_class_initializers);
  return *constructor;
}

RUNTIME_FUNCTION(Runtime_ApplyDecoratorsToFieldDefinition) {
  HandleScope scope(isolate);
  Factory* factory = isolate->factory();
  DirectHandle<Name> field_name = args.at<Name>(0);
  DirectHandle<Boolean> is_static = args.at<Boolean>(1);
  DirectHandle<Boolean> is_private = args.at<Boolean>(2);

  DirectHandle<String> field_name_string;
  if (IsTrue(*is_private)) {
    field_name_string = direct_handle(
        Cast<String>(Cast<Symbol>(field_name)->description()), isolate);
  } else {
    field_name_string = Cast<String>(field_name);
  }

  Handle<ArrayList> initializers = factory->NewArrayList(0);
  DirectHandle<ArrayList> extra_initializers = factory->NewArrayList(0);
  for (int i = 3; i < args.length(); i++) {
    Handle<JSDecoratorAccessObject> decorator_access_object =
        factory->NewJSDecoratorAccessObject(field_name);
    Handle<JSFunction> add_initializer_function =
        factory->NewDecoratorAddInitializerFunction(isolate,
                                                    extra_initializers);
    Handle<JSClassElementDecoratorContextObject> decorator_context_object =
        factory->NewJSClassElementDecoratorContextObject(
            factory->field_string(), decorator_access_object, is_static,
            is_private, field_name_string, add_initializer_function);

    Handle<Object> initializer;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, initializer,
        RunNonAutoAccessorDecorator(
            isolate, args.at<Object>(i), factory->undefined_value(),
            add_initializer_function, decorator_context_object,
            &extra_initializers));

    if (IsCallable(*initializer)) {
      initializers = ArrayList::Add(isolate, initializers, initializer);
    }
  }

  DirectHandle<Tuple2> initializer_lists = isolate->factory()->NewTuple2(
      initializers, extra_initializers, AllocationType::kYoung);
  return *initializer_lists;
}

RUNTIME_FUNCTION(Runtime_ApplyDecoratorsToPublicMethodOrAccessorDefinition) {
  HandleScope scope(isolate);
  Factory* factory = isolate->factory();
  Handle<Object> value = args.at<Object>(0);
  DirectHandle<String> method_name = args.at<String>(1);
  DirectHandle<Boolean> is_static_object = args.at<Boolean>(2);
  DirectHandle<String> kind = args.at<String>(3);
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(4);
  DirectHandle<DecoratorDataAddendum> decorator_data_addendum(
      Cast<DecoratorDataAddendum>(class_boilerplate->decorator_data_addendum()),
      isolate);

  bool is_static = IsTrue(*is_static_object);
  DirectHandle<ArrayList> extra_initializers = direct_handle(
      is_static ? decorator_data_addendum->extra_static_initializers()
                : decorator_data_addendum->extra_instance_initializers(),
      isolate);

  for (int i = 5; i < args.length(); i++) {
    Handle<JSObject> decorator_access_object =
        NewPublicMethodOrAccessorAccessObject(isolate, method_name, kind);
    Handle<JSFunction> add_initializer_function =
        factory->NewDecoratorAddInitializerFunction(isolate,
                                                    extra_initializers);
    Handle<JSClassElementDecoratorContextObject> decorator_context_object =
        factory->NewJSClassElementDecoratorContextObject(
            kind, decorator_access_object, is_static_object,
            factory->false_value(), method_name, add_initializer_function);
    Handle<Object> new_value;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, new_value,
        RunNonAutoAccessorDecorator(
            isolate, args.at<Object>(i), value, add_initializer_function,
            decorator_context_object, &extra_initializers));

    if (IsCallable(*new_value)) {
      value = new_value;
    }
  }

  if (is_static) {
    decorator_data_addendum->set_extra_static_initializers(*extra_initializers);
  } else {
    decorator_data_addendum->set_extra_instance_initializers(
        *extra_initializers);
  }
  return *value;
}

RUNTIME_FUNCTION(Runtime_ApplyDecoratorsToPrivateMethodOrAccessorDefinition) {
  HandleScope scope(isolate);
  Factory* factory = isolate->factory();
  Handle<Object> value = args.at<Object>(0);
  DirectHandle<String> method_name = args.at<String>(1);
  DirectHandle<Boolean> is_static_obj = args.at<Boolean>(2);
  DirectHandle<String> kind = args.at<String>(3);
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(4);
  Handle<Object> private_check_object = args.at<Object>(5);

  bool is_static = IsTrue(*is_static_obj);
  DirectHandle<DecoratorDataAddendum> decorator_data_addendum(
      Cast<DecoratorDataAddendum>(class_boilerplate->decorator_data_addendum()),
      isolate);
  DirectHandle<ArrayList> extra_initializers = direct_handle(
      is_static ? decorator_data_addendum->extra_static_initializers()
                : decorator_data_addendum->extra_instance_initializers(),
      isolate);

  std::vector<Handle<Context>> access_contexts;
  bool access_contexts_need_update = false;
  for (int i = 6; i < args.length(); i++) {
    Handle<Context> decorator_access_context =
        NewDecoratorPrivateMethodOrAccessorAccessContext(
            isolate, private_check_object, value);
    Handle<JSObject> decorator_access_object =
        NewPrivateMethodOrAccessorAccessObject(isolate,
                                               decorator_access_context, kind);
    Handle<JSFunction> add_initializer_function =
        factory->NewDecoratorAddInitializerFunction(isolate,
                                                    extra_initializers);
    Handle<JSClassElementDecoratorContextObject> decorator_context_object =
        factory->NewJSClassElementDecoratorContextObject(
            kind, decorator_access_object, is_static_obj, factory->true_value(),
            method_name, add_initializer_function);

    Handle<Object> new_value;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, new_value,
        RunNonAutoAccessorDecorator(
            isolate, args.at<Object>(i), value, add_initializer_function,
            decorator_context_object, &extra_initializers));

    access_contexts.emplace_back(decorator_access_context);
    if (IsCallable(*new_value)) {
      access_contexts_need_update = true;
      value = new_value;
    }
  }

  if (access_contexts_need_update) {
    for (auto& context : access_contexts) {
      context->set(DecoratorsBuiltins::kPrivateFunctionContextSlot, *value);
    }
  }

  if (is_static) {
    decorator_data_addendum->set_extra_static_initializers(*extra_initializers);
  } else {
    decorator_data_addendum->set_extra_instance_initializers(
        *extra_initializers);
  }
  return *value;
}

RUNTIME_FUNCTION(Runtime_ApplyDecoratorsToPrivateAutoAccessorDefinition) {
  HandleScope scope(isolate);
  Factory* factory = isolate->factory();
  Handle<Object> getter = args.at<Object>(0);
  Handle<Object> setter = args.at<Object>(1);
  DirectHandle<String> name = args.at<String>(2);
  DirectHandle<Boolean> is_static = args.at<Boolean>(3);
  Handle<Object> private_check_object = args.at<Object>(4);

  DirectHandle<ArrayList> extra_initializers = factory->NewArrayList(0);
  Handle<ArrayList> initializers = factory->NewArrayList(0);

  std::vector<Handle<Context>> getter_access_contexts;
  std::vector<Handle<Context>> setter_access_contexts;
  bool getter_access_contexts_need_update = false;
  bool setter_access_contexts_need_update = false;
  for (int i = 5; i < args.length(); i++) {
    Handle<Context> decorator_access_get_context =
        NewDecoratorPrivateMethodOrAccessorAccessContext(
            isolate, private_check_object, getter);
    Handle<Context> decorator_access_set_context =
        NewDecoratorPrivateMethodOrAccessorAccessContext(
            isolate, private_check_object, setter);
    Handle<JSObject> decorator_access_object =
        factory->NewJSDecoratorPrivateAutoAccessorAccessObject(
            decorator_access_get_context, decorator_access_set_context);
    Handle<JSFunction> add_initializer_function =
        factory->NewDecoratorAddInitializerFunction(isolate,
                                                    extra_initializers);
    Handle<JSClassElementDecoratorContextObject> decorator_context_object =
        factory->NewJSClassElementDecoratorContextObject(
            factory->accessor_string(), decorator_access_object, is_static,
            factory->true_value(), name, add_initializer_function);

    RETURN_FAILURE_ON_EXCEPTION(
        isolate, RunAutoAccessorDecorator(
                     isolate, args.at<Object>(i), add_initializer_function,
                     decorator_context_object, &getter, &setter, &initializers,
                     &extra_initializers, &getter_access_contexts_need_update,
                     &setter_access_contexts_need_update));

    getter_access_contexts.emplace_back(decorator_access_get_context);
    setter_access_contexts.emplace_back(decorator_access_set_context);
  }

  if (getter_access_contexts_need_update) {
    for (auto& context : getter_access_contexts) {
      context->set(DecoratorsBuiltins::kPrivateFunctionContextSlot, *getter);
    }
  }

  if (setter_access_contexts_need_update) {
    for (auto& context : setter_access_contexts) {
      context->set(DecoratorsBuiltins::kPrivateFunctionContextSlot, *setter);
    }
  }

  DirectHandle<Tuple2> initializer_lists = factory->NewTuple2(
      initializers, extra_initializers, AllocationType::kYoung);

  // Private Auto Accessors need the accessor pair that will be directly
  // assigned to the private name variable.
  DirectHandle<AccessorPair> pair = isolate->factory()->NewAccessorPair();
  pair->SetComponents(*getter, *setter);
  DirectHandle<FixedArray> result = factory->NewFixedArray(2);
  result->set(0, *pair);
  result->set(1, *initializer_lists);
  return *factory->NewJSArrayWithElements(result);
}

RUNTIME_FUNCTION(Runtime_ApplyDecoratorsToPublicAutoAccessorDefinition) {
  HandleScope scope(isolate);
  Factory* factory = isolate->factory();
  Handle<Object> getter = args.at<Object>(0);
  Handle<Object> setter = args.at<Object>(1);
  DirectHandle<String> name = args.at<String>(2);
  DirectHandle<Boolean> is_static = args.at<Boolean>(3);

  DirectHandle<ArrayList> extra_initializers = factory->NewArrayList(0);
  Handle<ArrayList> initializers = factory->NewArrayList(0);
  for (int i = 4; i < args.length(); i++) {
    Handle<JSDecoratorAccessObject> decorator_access_object =
        factory->NewJSDecoratorAccessObject(name);
    Handle<JSFunction> add_initializer_function =
        factory->NewDecoratorAddInitializerFunction(isolate,
                                                    extra_initializers);
    Handle<JSClassElementDecoratorContextObject> decorator_context_object =
        factory->NewJSClassElementDecoratorContextObject(
            factory->accessor_string(), decorator_access_object, is_static,
            factory->false_value(), name, add_initializer_function);

    RETURN_FAILURE_ON_EXCEPTION(
        isolate, RunAutoAccessorDecorator(
                     isolate, args.at<Object>(i), add_initializer_function,
                     decorator_context_object, &getter, &setter, &initializers,
                     &extra_initializers, nullptr, nullptr));
  }

  DirectHandle<Tuple2> initializer_lists = factory->NewTuple2(
      initializers, extra_initializers, AllocationType::kYoung);

  // Public Auto-accessors need the individual accessor components, as each
  // of them will be passed an argument to `Runtime::kDefineClas`.
  DirectHandle<FixedArray> result = factory->NewFixedArray(3);
  result->set(0, *getter);
  result->set(1, *setter);
  result->set(2, *initializer_lists);
  return *factory->NewJSArrayWithElements(result);
}

RUNTIME_FUNCTION(Runtime_MakeRunExtraInitializersFunction) {
  HandleScope scope(isolate);
  DirectHandle<ClassBoilerplate> class_boilerplate =
      args.at<ClassBoilerplate>(0);
  DirectHandle<DecoratorDataAddendum> decorator_data_addendum(
      Cast<DecoratorDataAddendum>(class_boilerplate->decorator_data_addendum()),
      isolate);
  if (decorator_data_addendum->extra_instance_initializers()->length() == 0) {
    return ReadOnlyRoots(isolate).undefined_value();
  }
  DirectHandle<ArrayList> extra_initializers(
      decorator_data_addendum->extra_instance_initializers(), isolate);
  return *isolate->factory()->NewDecoratorRunExtraInitializersFunction(
      isolate, extra_initializers);
}

namespace {

enum class SuperMode { kLoad, kStore };

MaybeDirectHandle<JSReceiver> GetSuperHolder(Isolate* isolate,
                                             DirectHandle<JSObject> home_object,
                                             SuperMode mode, PropertyKey* key) {
  if (IsAccessCheckNeeded(*home_object) &&
      !isolate->MayAccess(isolate->native_context(), home_object)) {
    RETURN_ON_EXCEPTION(isolate, isolate->ReportFailedAccessCheck(home_object));
    UNREACHABLE();
  }

  PrototypeIterator iter(isolate, home_object);
  DirectHandle<Object> proto = PrototypeIterator::GetCurrent(iter);
  if (!IsJSReceiver(*proto)) {
    MessageTemplate message =
        mode == SuperMode::kLoad
            ? MessageTemplate::kNonObjectPropertyLoadWithProperty
            : MessageTemplate::kNonObjectPropertyStoreWithProperty;
    DirectHandle<Name> name = key->GetName(isolate);
    THROW_NEW_ERROR(isolate, NewTypeError(message, proto, name));
  }
  return Cast<JSReceiver>(proto);
}

MaybeHandle<Object> LoadFromSuper(Isolate* isolate,
                                  DirectHandle<JSAny> receiver,
                                  DirectHandle<JSObject> home_object,
                                  PropertyKey* key) {
  DirectHandle<JSReceiver> holder;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, holder,
      GetSuperHolder(isolate, home_object, SuperMode::kLoad, key));
  LookupIterator it(isolate, receiver, *key, holder);
  Handle<Object> result;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result, Object::GetProperty(&it));
  return result;
}

}  // anonymous namespace

RUNTIME_FUNCTION(Runtime_LoadFromSuper) {
  HandleScope scope(isolate);
  DCHECK_EQ(3, args.length());
  DirectHandle<JSAny> receiver = args.at<JSAny>(0);
  DirectHandle<JSObject> home_object = args.at<JSObject>(1);
  DirectHandle<Name> name = args.at<Name>(2);

  PropertyKey key(isolate, name);

  RETURN_RESULT_OR_FAILURE(isolate,
                           LoadFromSuper(isolate, receiver, home_object, &key));
}


RUNTIME_FUNCTION(Runtime_LoadKeyedFromSuper) {
  HandleScope scope(isolate);
  DCHECK_EQ(3, args.length());
  DirectHandle<JSAny> receiver = args.at<JSAny>(0);
  DirectHandle<JSObject> home_object = args.at<JSObject>(1);
  // TODO(ishell): To improve performance, consider performing the to-string
  // conversion of {key} before calling into the runtime.
  DirectHandle<Object> key = args.at(2);

  bool success;
  PropertyKey lookup_key(isolate, key, &success);
  if (!success) return ReadOnlyRoots(isolate).exception();

  RETURN_RESULT_OR_FAILURE(
      isolate, LoadFromSuper(isolate, receiver, home_object, &lookup_key));
}

namespace {

MaybeHandle<Object> StoreToSuper(Isolate* isolate,
                                 DirectHandle<JSObject> home_object,
                                 DirectHandle<JSAny> receiver, PropertyKey* key,
                                 Handle<Object> value,
                                 StoreOrigin store_origin) {
  DirectHandle<JSReceiver> holder;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, holder,
      GetSuperHolder(isolate, home_object, SuperMode::kStore, key));
  LookupIterator it(isolate, receiver, *key, holder);
  MAYBE_RETURN(Object::SetSuperProperty(&it, value, store_origin),
               MaybeHandle<Object>());
  return value;
}

}  // anonymous namespace

RUNTIME_FUNCTION(Runtime_StoreToSuper) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  DirectHandle<JSAny> receiver = args.at<JSAny>(0);
  DirectHandle<JSObject> home_object = args.at<JSObject>(1);
  DirectHandle<Name> name = args.at<Name>(2);
  Handle<Object> value = args.at(3);

  PropertyKey key(isolate, name);

  RETURN_RESULT_OR_FAILURE(
      isolate, StoreToSuper(isolate, home_object, receiver, &key, value,
                            StoreOrigin::kNamed));
}

RUNTIME_FUNCTION(Runtime_StoreKeyedToSuper) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  DirectHandle<JSAny> receiver = args.at<JSAny>(0);
  DirectHandle<JSObject> home_object = args.at<JSObject>(1);
  // TODO(ishell): To improve performance, consider performing the to-string
  // conversion of {key} before calling into the runtime.
  DirectHandle<Object> key = args.at(2);
  Handle<Object> value = args.at(3);

  bool success;
  PropertyKey lookup_key(isolate, key, &success);
  if (!success) return ReadOnlyRoots(isolate).exception();

  RETURN_RESULT_OR_FAILURE(
      isolate, StoreToSuper(isolate, home_object, receiver, &lookup_key, value,
                            StoreOrigin::kMaybeKeyed));
}

}  // namespace internal
}  // namespace v8
