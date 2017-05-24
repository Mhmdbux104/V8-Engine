// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/runtime/runtime-utils.h"

#include <stdlib.h>
#include <limits>
#include <unordered_map>

#include "src/accessors.h"
#include "src/arguments.h"
#include "src/debug/debug.h"
#include "src/elements.h"
#include "src/frames-inl.h"
#include "src/isolate-inl.h"
#include "src/messages.h"
#include "src/objects/literal-objects-inl.h"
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
  CONVERT_ARG_HANDLE_CHECKED(JSFunction, constructor, 0);
  Handle<Object> name(constructor->shared()->name(), isolate);
  THROW_NEW_ERROR_RETURN_FAILURE(
      isolate, NewTypeError(MessageTemplate::kConstructorNonCallable, name));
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

Object* ThrowNotSuperConstructor(Isolate* isolate, Handle<Object> constructor,
                                 Handle<JSFunction> function) {
  Handle<Object> super_name;
  if (constructor->IsJSFunction()) {
    super_name = handle(Handle<JSFunction>::cast(constructor)->shared()->name(),
                        isolate);
  } else if (constructor->IsOddball()) {
    DCHECK(constructor->IsNull(isolate));
    super_name = isolate->factory()->null_string();
  } else {
    super_name = Object::NoSideEffectsToString(isolate, constructor);
  }
  // null constructor
  if (Handle<String>::cast(super_name)->length() == 0) {
    super_name = isolate->factory()->null_string();
  }
  Handle<Object> function_name(function->shared()->name(), isolate);
  // anonymous class
  if (Handle<String>::cast(function_name)->length() == 0) {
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
  CONVERT_ARG_HANDLE_CHECKED(Object, constructor, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSFunction, function, 1);
  return ThrowNotSuperConstructor(isolate, constructor, function);
}

RUNTIME_FUNCTION(Runtime_HomeObjectSymbol) {
  DCHECK_EQ(0, args.length());
  return isolate->heap()->home_object_symbol();
}

namespace {

const int kFirstComputedNameArgumentIndex = 3;

enum PropertiesKind {
  kStaticProperties,
  kInstanceProperties,
};

class AccessorPairAllocator {
 public:
  AccessorPairAllocator(Isolate* isolate, int capacity)
    : isolate_(isolate),
      index_(0) {
    if (capacity > 0) {
      storage_ = isolate->factory()->NewFixedArray(
          capacity * kAccessorPairSizeInWords);
    }
  }

  ~AccessorPairAllocator() {
    if (!storage_.is_null()) {
      int elements_to_trim = storage_->length() - index_;
      Heap* heap = isolate_->heap();
      heap->RightTrimFixedArray(*storage_, elements_to_trim);
      STATIC_ASSERT(FixedArray::kHeaderSize == 2 * kPointerSize);
      storage_->set_map_no_write_barrier(heap->two_pointer_filler_map());
    }
  }

  AccessorPair* NewAccessorPair() {
    // Since we are "allocating" objects inside fixed array no GC is allowed.
    DCHECK(!AllowHeapAllocation::IsAllowed());
    DCHECK(!storage_.is_null());
    DCHECK_LE(index_ + kAccessorPairSizeInWords, storage_->length());
    int offset = storage_->OffsetOfElementAt(index_);
    Address tagged_storage_address = reinterpret_cast<byte*>(*storage_);
    AccessorPair* pair =
        reinterpret_cast<AccessorPair*>(tagged_storage_address + offset);
    index_ += kAccessorPairSizeInWords;
    pair->set_map_no_write_barrier(isolate_->heap()->accessor_pair_map());
    return pair;
  }

 private:
  static const int kAccessorPairSizeInWords = 3;
  STATIC_ASSERT(AccessorPair::kSize == kAccessorPairSizeInWords * kPointerSize);

  Isolate* isolate_;
  Handle<FixedArray> storage_;
  int index_;
};


template<PropertiesKind properties_kind>
void AddDescriptorsByTemplate(Isolate* isolate, Handle<Map> map,
                              Handle<ClassBoilerplate> class_boilerplate,
                              Handle<JSObject> receiver,
                              PropertiesKind properties_kind1, Arguments& args) {
//  Factory* factory = isolate->factory();
  Handle<DescriptorArray> descriptors(map->instance_descriptors(), isolate);

  int properties_count = properties_kind == kStaticProperties
                             ? class_boilerplate->static_methods_count()
                             : class_boilerplate->instance_methods_count();

  int accessor_methods_count = properties_kind == kStaticProperties
                             ? class_boilerplate->static_accessor_methods_count()
                             : class_boilerplate->instance_accessor_methods_count();

  AccessorPairAllocator accessor_pair_allocator(isolate,
                                                accessor_methods_count);
  // Since we put raw pointers into the hash table.
  DisallowHeapAllocation no_gc;
  DisallowHandleAllocation no_handles;

  std::unordered_map<Name*, int> descriptor_table;

  bool have_seen_computed_name = false;
  int number_of_own_descriptors = map->NumberOfOwnDescriptors();

  // Add existing descriptors to the table.
  for (int i = 0; i < number_of_own_descriptors; i++) {
    Name* name = descriptors->GetKey(i);
    descriptor_table.insert(std::make_pair(name, i));
  }
  descriptors->SetNumberOfDescriptors(number_of_own_descriptors + properties_count);

  for (int i = 0; i < properties_count; i++) {
    HandleScope scope(isolate);
    int flags;
    Object* raw_name;
    Handle<Object> maybe_name;
    int closure_argument_index;
    {
      std::tie(flags, raw_name, closure_argument_index) =
          properties_kind == kStaticProperties
              ? class_boilerplate->static_method(i)
              : class_boilerplate->instance_method(i);

      unsigned computed_name_index =
          MethodFlags::ComputedNameIndexBits::decode(flags);

      if (computed_name_index != MethodFlags::kInvalidComputedNameIndex) {
        have_seen_computed_name = true;
        maybe_name =
            args.at(computed_name_index + kFirstComputedNameArgumentIndex);
      } else {
        maybe_name = Handle<Object>(&raw_name);
      }
    }
    if (!maybe_name->IsName()) {
      // TODO(ishell): handle this case.
      continue;
    }
    Handle<Name> name = Handle<Name>::cast(maybe_name);

    MethodFlags::MethodKind method_kind =
        MethodFlags::MethodKindBits::decode(flags);

    PropertyAttributes attribs = DONT_ENUM;

    Handle<JSFunction> method = args.at<JSFunction>(
        closure_argument_index + kFirstComputedNameArgumentIndex);

//    if (MethodFlags::NeedsSetFunctionNameBits::decode(flags)) {
//      JSFunction::SetName(method, name, isolate->factory()->empty_string());
//    }
//    if (MethodFlags::NeedsHomeObjectBits::decode(flags)) {
//      JSObject::DefinePropertyOrElementIgnoreAttributes(
//          method, factory->home_object_symbol(), receiver, DONT_ENUM)
//          .Check();
//    }

    Descriptor d;
    AccessorPair* raw_pair;
    if (have_seen_computed_name || method_kind != MethodFlags::kNormal) {
      DCHECK_EQ(*descriptors, map->instance_descriptors());
      auto iter = descriptor_table.find(*name);
      if (iter != descriptor_table.end()) {
        int descriptor = iter->second;

        // Replace existing descriptor.
        if (method_kind != MethodFlags::kNormal) {
          {
            Object* value = descriptors->GetValue(descriptor);
            if (value->IsAccessorPair()) {
              // Update existing accessor pair in-place.
              raw_pair = AccessorPair::cast(value);
            } else {
              // Create new accessor pair.
              raw_pair = accessor_pair_allocator.NewAccessorPair();
            }
          }
          if (method_kind == MethodFlags::kGetter) {
            raw_pair->set_getter(*method);
          } else {
            DCHECK_EQ(MethodFlags::kSetter, method_kind);
            raw_pair->set_setter(*method);
          }
          Handle<AccessorPair> pair(&raw_pair);
          d = Descriptor::AccessorConstant(name, pair, attribs);

        } else {
          d = Descriptor::DataConstant(name, method, attribs);
        }
        // Update existing descriptor preserving the sorted key index.
//        int sorted_key_index = descriptors->GetSortedKeyIndex(descriptor);
        descriptors->Set(descriptor, &d);
//        descriptors->SetSortedKey(descriptor, sorted_key_index);
        continue;
      }
      // Proceed appending a new descriptor.
    }

    if (method_kind == MethodFlags::kNormal) {
      d = Descriptor::DataConstant(name, method, attribs);
    } else {
      raw_pair = accessor_pair_allocator.NewAccessorPair();
      if (method_kind == MethodFlags::kGetter) {
        raw_pair->set_getter(*method);
      } else {
        DCHECK_EQ(MethodFlags::kSetter, method_kind);
        raw_pair->set_setter(*method);
      }
      Handle<AccessorPair> pair(&raw_pair);
      d = Descriptor::AccessorConstant(name, pair, attribs);
    }
    DCHECK_EQ(number_of_own_descriptors, descriptor_table.size());
    descriptor_table.insert(std::make_pair(*name, number_of_own_descriptors));
    descriptors->Set(number_of_own_descriptors++, &d);
  }

//  if (properties_kind == kStaticProperties) {
//    DCHECK_EQ(*descriptors, map->instance_descriptors());
//    // Set class name accessor if the "name" method was not added yet.
//    Handle<String> name = factory->name_string();
//    auto iter = descriptor_table.find(*name);
//    if (iter != descriptor_table.end()) {
//      int descriptor = iter->second;
//      PropertyAttributes attribs =
//          static_cast<PropertyAttributes>(DONT_ENUM | READ_ONLY);
//      Handle<AccessorInfo> accessor_info =
//          Accessors::FunctionNameInfo(isolate, attribs);
//      DCHECK_EQ(*name, accessor_info->name());
//      Descriptor d = Descriptor::AccessorConstant(name, accessor_info, attribs);
//
//      DCHECK_EQ(number_of_own_descriptors, descriptor_table.size());
//      descriptor_table.insert(std::make_pair(*name, number_of_own_descriptors));
//      descriptors->Set(number_of_own_descriptors++, &d);
//    }
//  }

  descriptors->SetNumberOfDescriptors(number_of_own_descriptors);
  map->SetNumberOfOwnDescriptors(number_of_own_descriptors);
  descriptors->Sort();
}

Handle<JSObject> CreateClassPrototype(
    Isolate* isolate, Handle<ClassBoilerplate> class_boilerplate,
    Handle<Object> prototype_parent, Handle<JSFunction> constructor,
    Arguments& args) {
  Factory* factory = isolate->factory();

  // Reserve in-object space for "constructor" property.
  const int kInobjectFields = 1;

  Handle<Map> map = factory->NewMap(
      JS_OBJECT_TYPE, JSObject::kHeaderSize + kInobjectFields * kPointerSize);
  map->set_is_prototype_map(true);
  map->SetInObjectProperties(kInobjectFields);
  Map::SetPrototype(map, prototype_parent);
  map->SetConstructor(*constructor);

  // Reserve descriptor space for "constructor" and instance methods.
  Map::EnsureDescriptorSlack(map,
                             1 + class_boilerplate->instance_methods_count());

  int field_index = 0;
  {
    // Add constructor field.
    PropertyAttributes attribs = DONT_ENUM;
    Handle<FieldType> type_any = FieldType::Any(isolate);
    Descriptor d = Descriptor::DataField(factory->constructor_string(),
                                         field_index++, attribs, kConst,
                                         Representation::Tagged(), type_any);
    map->AppendDescriptor(&d);
  }

  // The size of the prototype object is known at this point.
  // So we can create it now and then add the rest instance methods to the map.
  Handle<JSObject> prototype = factory->NewJSObjectFromMap(map);
  {
    FieldIndex field_index = FieldIndex::ForDescriptor(*map, 0);
    prototype->RawFastPropertyAtPut(field_index, *constructor);
  }

  AddDescriptorsByTemplate<kInstanceProperties>(isolate, map, class_boilerplate, prototype,
                           kInstanceProperties, args);
  return prototype;
}

Handle<JSFunction> CreateClassConstructor(
    Isolate* isolate, Handle<ClassBoilerplate> class_boilerplate,
    Handle<JSFunction> constructor, Handle<Object> constructor_parent,
    Arguments& args) {
  Factory* factory = isolate->factory();

  int static_methods_count = class_boilerplate->static_methods_count();

  // Reserve in-object space for "start_position" and "end_position" properties.
  const int kInobjectFields = 0;

  Handle<Map> map;
  if (static_methods_count == 0) {
    Handle<Map> class_function_map(
        isolate->native_context()->class_function_map(), isolate);
    map = Map::Copy(class_function_map, "New Class definition", 1);
    if (!constructor_parent.is_null()) {
      Map::SetPrototype(map, constructor_parent);
    }

  } else {
    map = factory->NewMap(JS_FUNCTION_TYPE,
                          JSFunction::kSize + kInobjectFields * kPointerSize);
    map->set_is_constructor(true);
    map->set_is_callable();
    map->SetInObjectProperties(kInobjectFields);
    if (!constructor_parent.is_null()) {
      Map::SetPrototype(map, constructor_parent);
    } else {
      Handle<Object> empty_function(
          isolate->native_context()->class_function_map()->prototype(), isolate);
      Map::SetPrototype(map, empty_function);
    }

    // Reserve descriptor space for "length", "prototype", "start_position",
    // "end_position", "name" and static methods.
    Map::EnsureDescriptorSlack(map, 5 + static_methods_count);

    int field_index = 0;
    STATIC_ASSERT(JSFunction::kLengthDescriptorIndex == 0);
    {
      // Add length.
      PropertyAttributes attribs =
          static_cast<PropertyAttributes>(DONT_ENUM | READ_ONLY);
      Handle<AccessorInfo> length =
          Accessors::FunctionLengthInfo(isolate, attribs);
      Descriptor d = Descriptor::AccessorConstant(
          handle(Name::cast(length->name())), length, attribs);
      map->AppendDescriptor(&d);
    }
    {
      // Add prototype.
      PropertyAttributes attribs =
          static_cast<PropertyAttributes>(DONT_ENUM | DONT_DELETE | READ_ONLY);
      Handle<AccessorInfo> prototype =
          Accessors::FunctionPrototypeInfo(isolate, attribs);
      Descriptor d = Descriptor::AccessorConstant(
          Handle<Name>(Name::cast(prototype->name())), prototype, attribs);
      map->AppendDescriptor(&d);
    }
    {
      PropertyAttributes attribs = DONT_ENUM;
      Handle<FieldType> type_any = FieldType::Any(isolate);
      Descriptor d = Descriptor::DataField(factory->class_start_position_symbol(),
                                           field_index++, attribs, kConst,
                                           Representation::Smi(), type_any);
      map->AppendDescriptor(&d);
      d = Descriptor::DataField(factory->class_end_position_symbol(),
                                field_index++, attribs, kConst,
                                Representation::Smi(), type_any);
      map->AppendDescriptor(&d);
    }
  }

//  // The size of the function object is known at this point.
//  // So we can create it now and then add the rest static methods to the map.
//  Handle<Context> context(isolate->context(), isolate);
//  Handle<JSFunction> constructor =
//      isolate->factory()->NewFunctionFromSharedFunctionInfo(
//          map, constructor_shared_info, context);

  AddDescriptorsByTemplate<kStaticProperties>(isolate, map, class_boilerplate, constructor,
                           kStaticProperties, args);

  DCHECK_EQ(constructor->map()->instance_size(), map->instance_size());
  JSObject::MigrateToMap(constructor, map);

  return constructor;
}

MaybeHandle<Object> DefineClass(
    Isolate* isolate, Handle<ClassBoilerplate> class_boilerplate,
    Handle<JSFunction> constructor, Handle<Object> super_class,
    Arguments& args) {
  Handle<Object> prototype_parent;
  Handle<Object> constructor_parent;

  if (super_class->IsTheHole(isolate)) {
    prototype_parent = isolate->initial_object_prototype();
  } else {
    if (super_class->IsNull(isolate)) {
      prototype_parent = isolate->factory()->null_value();
    } else if (super_class->IsConstructor()) {
      DCHECK(!super_class->IsJSFunction() ||
             !IsResumableFunction(
                 Handle<JSFunction>::cast(super_class)->shared()->kind()));
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, prototype_parent,
          Runtime::GetObjectProperty(isolate, super_class,
                                     isolate->factory()->prototype_string()),
          Object);
      if (!prototype_parent->IsNull(isolate) &&
          !prototype_parent->IsJSReceiver()) {
        THROW_NEW_ERROR(
            isolate, NewTypeError(MessageTemplate::kPrototypeParentNotAnObject,
                                  prototype_parent),
            Object);
      }
      constructor_parent = super_class;
    } else {
      THROW_NEW_ERROR(isolate,
                      NewTypeError(MessageTemplate::kExtendsValueNotConstructor,
                                   super_class),
                      Object);
    }
  }

  CreateClassConstructor(isolate, class_boilerplate, constructor,
                         constructor_parent, args);

  Handle<JSObject> prototype = CreateClassPrototype(
      isolate, class_boilerplate, prototype_parent, constructor, args);
  constructor->set_prototype_or_initial_map(*prototype);

  // Install private properties that are used to construct the FunctionToString.
//  int start_position = class_boilerplate->start_position();
//  RETURN_ON_EXCEPTION(
//      isolate,
//      Object::SetProperty(
//          constructor, isolate->factory()->class_start_position_symbol(),
//          handle(Smi::FromInt(start_position), isolate), STRICT),
//      Object);
//  int end_position = class_boilerplate->end_position();
//  RETURN_ON_EXCEPTION(
//      isolate, Object::SetProperty(
//                   constructor, isolate->factory()->class_end_position_symbol(),
//                   handle(Smi::FromInt(end_position), isolate), STRICT),
//      Object);
  return constructor;
}

}  // namespace

RUNTIME_FUNCTION(Runtime_DefineClass) {
  HandleScope scope(isolate);
  DCHECK_LE(kFirstComputedNameArgumentIndex, args.length());
  CONVERT_ARG_HANDLE_CHECKED(ClassBoilerplate, class_boilerplate, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSFunction, constructor, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, super_class, 2);

  RETURN_RESULT_OR_FAILURE(isolate,
                           DefineClass(isolate, class_boilerplate, constructor,
                                       super_class, args));
}

namespace {
void InstallClassNameAccessor(Isolate* isolate, Handle<JSObject> object) {
  PropertyAttributes attrs =
      static_cast<PropertyAttributes>(DONT_ENUM | READ_ONLY);
  // Cannot fail since this should only be called when creating an object
  // literal.
  CHECK(!JSObject::SetAccessor(
             object, Accessors::FunctionNameInfo(object->GetIsolate(), attrs))
             .is_null());
}
}  // anonymous namespace

RUNTIME_FUNCTION(Runtime_InstallClassNameAccessor) {
  HandleScope scope(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(JSObject, object, 0);
  InstallClassNameAccessor(isolate, object);
  return *object;
}

RUNTIME_FUNCTION(Runtime_InstallClassNameAccessorWithCheck) {
  HandleScope scope(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(JSObject, object, 0);

  // If a property named "name" is already defined, exit.
  Handle<Name> key = isolate->factory()->name_string();
  if (JSObject::HasRealNamedProperty(object, key).FromMaybe(false)) {
    return *object;
  }

  // Define the "name" accessor.
  InstallClassNameAccessor(isolate, object);
  return *object;
}

namespace {

enum class SuperMode { kLoad, kStore };

MaybeHandle<JSReceiver> GetSuperHolder(
    Isolate* isolate, Handle<Object> receiver, Handle<JSObject> home_object,
    SuperMode mode, MaybeHandle<Name> maybe_name, uint32_t index) {
  if (home_object->IsAccessCheckNeeded() &&
      !isolate->MayAccess(handle(isolate->context()), home_object)) {
    isolate->ReportFailedAccessCheck(home_object);
    RETURN_EXCEPTION_IF_SCHEDULED_EXCEPTION(isolate, JSReceiver);
  }

  PrototypeIterator iter(isolate, home_object);
  Handle<Object> proto = PrototypeIterator::GetCurrent(iter);
  if (!proto->IsJSReceiver()) {
    MessageTemplate::Template message =
        mode == SuperMode::kLoad ? MessageTemplate::kNonObjectPropertyLoad
                                 : MessageTemplate::kNonObjectPropertyStore;
    Handle<Name> name;
    if (!maybe_name.ToHandle(&name)) {
      name = isolate->factory()->Uint32ToString(index);
    }
    THROW_NEW_ERROR(isolate, NewTypeError(message, name, proto), JSReceiver);
  }
  return Handle<JSReceiver>::cast(proto);
}

MaybeHandle<Object> LoadFromSuper(Isolate* isolate, Handle<Object> receiver,
                                  Handle<JSObject> home_object,
                                  Handle<Name> name) {
  Handle<JSReceiver> holder;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, holder,
      GetSuperHolder(isolate, receiver, home_object, SuperMode::kLoad, name, 0),
      Object);
  LookupIterator it(receiver, name, holder);
  Handle<Object> result;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result, Object::GetProperty(&it), Object);
  return result;
}

MaybeHandle<Object> LoadElementFromSuper(Isolate* isolate,
                                         Handle<Object> receiver,
                                         Handle<JSObject> home_object,
                                         uint32_t index) {
  Handle<JSReceiver> holder;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, holder,
      GetSuperHolder(isolate, receiver, home_object, SuperMode::kLoad,
                     MaybeHandle<Name>(), index),
      Object);
  LookupIterator it(isolate, receiver, index, holder);
  Handle<Object> result;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result, Object::GetProperty(&it), Object);
  return result;
}

}  // anonymous namespace

RUNTIME_FUNCTION(Runtime_LoadFromSuper) {
  HandleScope scope(isolate);
  DCHECK_EQ(3, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, home_object, 1);
  CONVERT_ARG_HANDLE_CHECKED(Name, name, 2);

  RETURN_RESULT_OR_FAILURE(isolate,
                           LoadFromSuper(isolate, receiver, home_object, name));
}


RUNTIME_FUNCTION(Runtime_LoadKeyedFromSuper) {
  HandleScope scope(isolate);
  DCHECK_EQ(3, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, home_object, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, key, 2);

  uint32_t index = 0;

  if (key->ToArrayIndex(&index)) {
    RETURN_RESULT_OR_FAILURE(
        isolate, LoadElementFromSuper(isolate, receiver, home_object, index));
  }

  Handle<Name> name;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, name,
                                     Object::ToName(isolate, key));
  // TODO(verwaest): Unify using LookupIterator.
  if (name->AsArrayIndex(&index)) {
    RETURN_RESULT_OR_FAILURE(
        isolate, LoadElementFromSuper(isolate, receiver, home_object, index));
  }
  RETURN_RESULT_OR_FAILURE(isolate,
                           LoadFromSuper(isolate, receiver, home_object, name));
}

namespace {

MaybeHandle<Object> StoreToSuper(Isolate* isolate, Handle<JSObject> home_object,
                                 Handle<Object> receiver, Handle<Name> name,
                                 Handle<Object> value,
                                 LanguageMode language_mode) {
  Handle<JSReceiver> holder;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, holder,
                             GetSuperHolder(isolate, receiver, home_object,
                                            SuperMode::kStore, name, 0),
                             Object);
  LookupIterator it(receiver, name, holder);
  MAYBE_RETURN(Object::SetSuperProperty(&it, value, language_mode,
                                        Object::CERTAINLY_NOT_STORE_FROM_KEYED),
               MaybeHandle<Object>());
  return value;
}

MaybeHandle<Object> StoreElementToSuper(Isolate* isolate,
                                        Handle<JSObject> home_object,
                                        Handle<Object> receiver, uint32_t index,
                                        Handle<Object> value,
                                        LanguageMode language_mode) {
  Handle<JSReceiver> holder;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, holder,
      GetSuperHolder(isolate, receiver, home_object, SuperMode::kStore,
                     MaybeHandle<Name>(), index),
      Object);
  LookupIterator it(isolate, receiver, index, holder);
  MAYBE_RETURN(Object::SetSuperProperty(&it, value, language_mode,
                                        Object::MAY_BE_STORE_FROM_KEYED),
               MaybeHandle<Object>());
  return value;
}

}  // anonymous namespace

RUNTIME_FUNCTION(Runtime_StoreToSuper_Strict) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, home_object, 1);
  CONVERT_ARG_HANDLE_CHECKED(Name, name, 2);
  CONVERT_ARG_HANDLE_CHECKED(Object, value, 3);

  RETURN_RESULT_OR_FAILURE(isolate, StoreToSuper(isolate, home_object, receiver,
                                                 name, value, STRICT));
}


RUNTIME_FUNCTION(Runtime_StoreToSuper_Sloppy) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, home_object, 1);
  CONVERT_ARG_HANDLE_CHECKED(Name, name, 2);
  CONVERT_ARG_HANDLE_CHECKED(Object, value, 3);

  RETURN_RESULT_OR_FAILURE(isolate, StoreToSuper(isolate, home_object, receiver,
                                                 name, value, SLOPPY));
}

static MaybeHandle<Object> StoreKeyedToSuper(
    Isolate* isolate, Handle<JSObject> home_object, Handle<Object> receiver,
    Handle<Object> key, Handle<Object> value, LanguageMode language_mode) {
  uint32_t index = 0;

  if (key->ToArrayIndex(&index)) {
    return StoreElementToSuper(isolate, home_object, receiver, index, value,
                               language_mode);
  }
  Handle<Name> name;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, name, Object::ToName(isolate, key),
                             Object);
  // TODO(verwaest): Unify using LookupIterator.
  if (name->AsArrayIndex(&index)) {
    return StoreElementToSuper(isolate, home_object, receiver, index, value,
                               language_mode);
  }
  return StoreToSuper(isolate, home_object, receiver, name, value,
                      language_mode);
}


RUNTIME_FUNCTION(Runtime_StoreKeyedToSuper_Strict) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, home_object, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, key, 2);
  CONVERT_ARG_HANDLE_CHECKED(Object, value, 3);

  RETURN_RESULT_OR_FAILURE(
      isolate,
      StoreKeyedToSuper(isolate, home_object, receiver, key, value, STRICT));
}


RUNTIME_FUNCTION(Runtime_StoreKeyedToSuper_Sloppy) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  CONVERT_ARG_HANDLE_CHECKED(Object, receiver, 0);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, home_object, 1);
  CONVERT_ARG_HANDLE_CHECKED(Object, key, 2);
  CONVERT_ARG_HANDLE_CHECKED(Object, value, 3);

  RETURN_RESULT_OR_FAILURE(
      isolate,
      StoreKeyedToSuper(isolate, home_object, receiver, key, value, SLOPPY));
}


RUNTIME_FUNCTION(Runtime_GetSuperConstructor) {
  SealHandleScope shs(isolate);
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_CHECKED(JSFunction, active_function, 0);
  Object* prototype = active_function->map()->prototype();
  if (!prototype->IsConstructor()) {
    HandleScope scope(isolate);
    return ThrowNotSuperConstructor(isolate, handle(prototype, isolate),
                                    handle(active_function, isolate));
  }
  return prototype;
}

}  // namespace internal
}  // namespace v8
