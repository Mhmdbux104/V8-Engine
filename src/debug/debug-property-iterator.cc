// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/debug/debug-property-iterator.h"

#include "src/api-inl.h"
#include "src/keys.h"
#include "src/objects/js-array-buffer-inl.h"
#include "src/property-descriptor.h"
#include "src/property-details.h"

namespace v8 {

std::unique_ptr<debug::PropertyIterator> debug::PropertyIterator::Create(
    v8::Local<v8::Object> v8_object) {
  internal::Isolate* isolate =
      reinterpret_cast<internal::Isolate*>(v8_object->GetIsolate());
  return std::unique_ptr<debug::PropertyIterator>(
      new internal::DebugPropertyIterator(isolate,
                                          Utils::OpenHandle(*v8_object)));
}

namespace internal {

DebugPropertyIterator::DebugPropertyIterator(Isolate* isolate,
                                             Handle<JSReceiver> receiver)
    : isolate_(isolate),
      prototype_iterator_(isolate, receiver, kStartAtReceiver,
                          PrototypeIterator::END_AT_NULL),
      stage_(Stage::kExoticIndices) {
  if (receiver->IsJSProxy()) prototype_iterator_.AdvanceIgnoringProxies();
  if (prototype_iterator_.IsAtEnd()) return;
  FillKeys();
  if (should_move_to_next_stage()) Advance();
}

bool DebugPropertyIterator::Done() const {
  return prototype_iterator_.IsAtEnd();
}

void DebugPropertyIterator::Advance() {
  ++current_;
  calculated_native_accessor_flags_ = false;
  calculated_attributes_ = false;
  calculated_own_property_descriptor_ = false;
  value_ = v8::MaybeLocal<v8::Value>();
  getter_ = v8::MaybeLocal<v8::Value>();
  setter_ = v8::MaybeLocal<v8::Value>();
  exception_ = v8::MaybeLocal<v8::Value>();
  while (should_move_to_next_stage()) {
    if (stage_ != Stage::kAllProperties) {
      stage_ = static_cast<Stage>(stage_ + 1);
    } else {
      stage_ = Stage::kExoticIndices;
      is_own_ = false;
      prototype_iterator_.AdvanceIgnoringProxies();
      if (prototype_iterator_.IsAtEnd()) {
        keys_ = Handle<FixedArray>::null();
        return;
      }
    }
    FillKeys();
  }
}

bool DebugPropertyIterator::enumerable() {
  if (stage_ == kExoticIndices) return true;
  if (stage_ == kEnumerableStrings) return true;
  CalculateAttributes();
  return !(attributes_ & PropertyAttributes::DONT_ENUM);
}

bool DebugPropertyIterator::configurable() {
  if (stage_ == kExoticIndices) return false;
  CalculateAttributes();
  return !(attributes_ & PropertyAttributes::DONT_DELETE);
}

bool DebugPropertyIterator::writable() {
  if (stage_ == kExoticIndices) return true;
  CalculateAttributes();
  return !(attributes_ & PropertyAttributes::READ_ONLY);
}

bool DebugPropertyIterator::is_native_accessor() {
  if (stage_ == kExoticIndices) return false;
  CalculateNativeAccessorFlags();
  return native_accessor_flags_;
}

bool DebugPropertyIterator::has_native_getter() {
  if (stage_ == kExoticIndices) return false;
  CalculateNativeAccessorFlags();
  return native_accessor_flags_ &
         static_cast<int>(debug::NativeAccessorType::HasGetter);
}

bool DebugPropertyIterator::has_native_setter() {
  if (stage_ == kExoticIndices) return false;
  CalculateNativeAccessorFlags();
  return native_accessor_flags_ &
         static_cast<int>(debug::NativeAccessorType::HasSetter);
}

Handle<Name> DebugPropertyIterator::raw_name() const {
  DCHECK(!Done());
  if (stage_ == kExoticIndices) {
    return isolate_->factory()->Uint32ToString(current_);
  } else {
    return Handle<Name>::cast(FixedArray::get(*keys_, current_, isolate_));
  }
}

v8::Local<v8::Name> DebugPropertyIterator::name() const {
  return Utils::ToLocal(raw_name());
}

v8::MaybeLocal<v8::Value> DebugPropertyIterator::value() {
  Handle<JSReceiver> receiver =
      PrototypeIterator::GetCurrent<JSReceiver>(prototype_iterator_);
  if (stage_ == kExoticIndices) {
    Handle<Object> result;
    if (JSReceiver::GetElement(isolate_, receiver, current_)
            .ToHandle(&result)) {
      return Utils::ToLocal(result);
    }
    return v8::MaybeLocal<v8::Value>();
  }
  CalculateOwnPropertyDescriptor();
  return value_;
}

v8::MaybeLocal<v8::Value> DebugPropertyIterator::getter() {
  CalculateOwnPropertyDescriptor();
  return getter_;
}

v8::MaybeLocal<v8::Value> DebugPropertyIterator::setter() {
  CalculateOwnPropertyDescriptor();
  return setter_;
}

v8::MaybeLocal<v8::Value> DebugPropertyIterator::exception() {
  return exception_;
}

bool DebugPropertyIterator::is_own() { return is_own_; }
bool DebugPropertyIterator::is_array_index() {
  if (stage_ == kExoticIndices) return true;
  uint32_t index = 0;
  return raw_name()->AsArrayIndex(&index);
}

void DebugPropertyIterator::FillKeys() {
  current_ = 0;
  exotic_length_ = 0;
  keys_ = Handle<FixedArray>::null();
  Handle<JSReceiver> receiver =
      PrototypeIterator::GetCurrent<JSReceiver>(prototype_iterator_);
  bool has_exotic_indices = receiver->IsJSTypedArray();
  if (stage_ == kExoticIndices) {
    if (!has_exotic_indices) return;
    exotic_length_ = static_cast<uint32_t>(
        Handle<JSTypedArray>::cast(receiver)->length_value());
    return;
  }
  bool skip_indices = has_exotic_indices;
  PropertyFilter filter =
      stage_ == kEnumerableStrings ? ENUMERABLE_STRINGS : ALL_PROPERTIES;
  if (!KeyAccumulator::GetKeys(receiver, KeyCollectionMode::kOwnOnly, filter,
                               GetKeysConversion::kConvertToString, false,
                               skip_indices)
           .ToHandle(&keys_)) {
    keys_ = Handle<FixedArray>::null();
  }
}

bool DebugPropertyIterator::should_move_to_next_stage() const {
  if (stage_ == kExoticIndices) return current_ >= exotic_length_;
  return keys_.is_null() || current_ >= static_cast<uint32_t>(keys_->length());
}

namespace {
int GetNativeAccessorDescriptorInternal(Handle<JSReceiver> object,
                                        Handle<Name> name) {
  uint32_t index;
  if (name->AsArrayIndex(&index)) {
    return static_cast<int>(debug::NativeAccessorType::None);
  }
  LookupIterator it =
      LookupIterator(object->GetIsolate(), object, name, LookupIterator::OWN);
  if (!it.IsFound()) return static_cast<int>(debug::NativeAccessorType::None);
  if (it.state() != LookupIterator::ACCESSOR) {
    return static_cast<int>(debug::NativeAccessorType::None);
  }
  Handle<Object> structure = it.GetAccessors();
  if (!structure->IsAccessorInfo()) {
    return static_cast<int>(debug::NativeAccessorType::None);
  }
  auto isolate = object->GetIsolate();
  int result = 0;
#define IS_BUILTIN_ACESSOR(_, name, ...)                    \
  if (*structure == *isolate->factory()->name##_accessor()) \
    result |= static_cast<int>(debug::NativeAccessorType::IsBuiltin);
  ACCESSOR_INFO_LIST_GENERATOR(IS_BUILTIN_ACESSOR, /* not used */)
#undef IS_BUILTIN_ACESSOR
  Handle<AccessorInfo> accessor_info = Handle<AccessorInfo>::cast(structure);
  if (accessor_info->getter()) {
    result |= static_cast<int>(debug::NativeAccessorType::HasGetter);
  }
  if (accessor_info->setter()) {
    result |= static_cast<int>(debug::NativeAccessorType::HasSetter);
  }
  return result;
}
}  // anonymous namespace

void DebugPropertyIterator::CalculateNativeAccessorFlags() {
  if (calculated_native_accessor_flags_) return;
  Handle<JSReceiver> receiver =
      PrototypeIterator::GetCurrent<JSReceiver>(prototype_iterator_);
  int flags = GetNativeAccessorDescriptorInternal(receiver, raw_name());
  if (flags & static_cast<int>(debug::NativeAccessorType::IsBuiltin)) {
    flags = 0;
  }
  calculated_native_accessor_flags_ = true;
  native_accessor_flags_ = flags;
}

void DebugPropertyIterator::CalculateAttributes() {
  if (calculated_attributes_) return;
  TryCatch try_catch(reinterpret_cast<v8::Isolate*>(isolate_));
  Handle<JSReceiver> receiver =
      PrototypeIterator::GetCurrent<JSReceiver>(prototype_iterator_);
  attributes_ = i::PropertyAttributes::NONE;
  if (!i::JSReceiver::GetPropertyAttributes(receiver, raw_name())
           .To(&attributes_)) {
    exception_ = try_catch.Exception();
  }
  calculated_attributes_ = true;
}

void DebugPropertyIterator::CalculateOwnPropertyDescriptor() {
  if (calculated_own_property_descriptor_) return;
  Handle<JSReceiver> receiver =
      PrototypeIterator::GetCurrent<JSReceiver>(prototype_iterator_);
  TryCatch try_catch(reinterpret_cast<v8::Isolate*>(isolate_));

  PropertyDescriptor descriptor;
  Maybe<bool> did_get_descriptor = JSReceiver::GetOwnPropertyDescriptor(
      isolate_, receiver, raw_name(), &descriptor);
  calculated_own_property_descriptor_ = true;
  if (did_get_descriptor.IsNothing()) {
    exception_ = try_catch.Exception();
  } else {
    if (!did_get_descriptor.FromJust()) return;
    if (descriptor.has_value()) {
      value_ = Utils::ToLocal(descriptor.value());
    }
    if (descriptor.has_get() &&
        !descriptor.get()->IsNullOrUndefined(isolate_)) {
      getter_ = Utils::ToLocal(descriptor.get());
    }
    if (descriptor.has_set() &&
        !descriptor.set()->IsNullOrUndefined(isolate_)) {
      setter_ = Utils::ToLocal(descriptor.set());
    }
  }
}
}  // namespace internal
}  // namespace v8
