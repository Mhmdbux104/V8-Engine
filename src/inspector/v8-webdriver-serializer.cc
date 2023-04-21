// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-webdriver-serializer.h"

#include "include/v8-container.h"
#include "include/v8-context.h"
#include "include/v8-date.h"
#include "include/v8-exception.h"
#include "include/v8-regexp.h"
#include "src/base/vector.h"
#include "src/debug/debug-interface.h"
#include "src/inspector/value-mirror.h"

namespace v8_inspector {

bool V8InternalIdTracker::SetInternalIdIfNeeded_Track_GetIsKnown(
    v8::Local<v8::Value> v8_value,
    protocol::DictionaryValue* current_protocol_value) {
  v8::MaybeLocal<v8::Value> maybeKnownValue =
      this->m_hashTable->Get(this->m_isolate, v8_value);

  if (!maybeKnownValue.IsEmpty()) {
    v8::Maybe<int32_t> maybeKnownObjectIndex =
        maybeKnownValue.ToLocalChecked()->Int32Value(this->m_context);

    if (!maybeKnownObjectIndex.IsNothing()) {
      int knownObjectIndex = maybeKnownObjectIndex.ToChecked();

      protocol::DictionaryValue* originalProtocolValue =
          this->m_known_values.at(knownObjectIndex);

      int internalId;
      if (!originalProtocolValue->getInteger("internalId", &internalId)) {
        internalId = this->m_counter;
        this->m_counter++;
      }

      originalProtocolValue->setInteger("internalId", internalId);
      current_protocol_value->setInteger("internalId", internalId);
    }

    return true;
  }

  this->m_known_values.push_back(current_protocol_value);
  size_t pos = this->m_known_values.size() - 1;

  this->m_hashTable = this->m_hashTable->Set(
      this->m_isolate, v8_value,
      v8::Integer::New(this->m_isolate, static_cast<int>(pos)));

  return false;
}
V8InternalIdTracker::V8InternalIdTracker(v8::Local<v8::Context> context) {
  this->m_context = context;
  this->m_isolate = context->GetIsolate();
  this->m_hashTable = v8::debug::EphemeronTable::New(this->m_isolate);
  this->m_counter = 1;
  // Maps v8 value to corresponding `DictionaryValue` value's index in the
  // `m_known_values`.
  this->m_known_values = std::vector<protocol::DictionaryValue*>();
}

namespace {
using protocol::Response;
std::unique_ptr<protocol::Value> SerializeRecursively(
    v8::Local<v8::Value> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<ValueMirror> mirror = ValueMirror::create(context, value);
  return mirror->buildWebDriverValue(context, max_depth - 1,
                                     internal_id_tracker);
}

std::unique_ptr<protocol::Value> DescriptionForDate(
    v8::Local<v8::Context> context, v8::Local<v8::Date> date) {
  v8::Isolate* isolate = context->GetIsolate();
  v8::TryCatch tryCatch(isolate);

  v8::Local<v8::String> dateISOString = date->ToISOString();
  return protocol::StringValue::create(
      toProtocolString(isolate, dateISOString));
}

String16 _descriptionForRegExpFlags(v8::Local<v8::RegExp> value) {
  String16Builder result_string_builder;
  v8::RegExp::Flags flags = value->GetFlags();
  if (flags & v8::RegExp::Flags::kHasIndices) result_string_builder.append('d');
  if (flags & v8::RegExp::Flags::kGlobal) result_string_builder.append('g');
  if (flags & v8::RegExp::Flags::kIgnoreCase) result_string_builder.append('i');
  if (flags & v8::RegExp::Flags::kLinear) result_string_builder.append('l');
  if (flags & v8::RegExp::Flags::kMultiline) result_string_builder.append('m');
  if (flags & v8::RegExp::Flags::kDotAll) result_string_builder.append('s');
  if (flags & v8::RegExp::Flags::kUnicode) result_string_builder.append('u');
  if (flags & v8::RegExp::Flags::kUnicodeSets) {
    result_string_builder.append('v');
  }
  if (flags & v8::RegExp::Flags::kSticky) result_string_builder.append('y');
  return result_string_builder.toString();
}

std::unique_ptr<protocol::DictionaryValue> SerializeRegexp(
    v8::Local<v8::RegExp> value, v8::Local<v8::Context> context) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();
  result->setString("type",
                    protocol::Runtime::WebDriverValue::TypeEnum::Regexp);

  std::unique_ptr<protocol::DictionaryValue> result_value =
      protocol::DictionaryValue::create();

  result_value->setValue(protocol::String("pattern"),
                         protocol::StringValue::create(toProtocolString(
                             context->GetIsolate(), value->GetSource())));

  String16 flags = _descriptionForRegExpFlags(value);
  if (!flags.isEmpty()) {
    result_value->setValue(protocol::String("flags"),
                           protocol::StringValue::create(flags));
  }

  result->setValue("value", std::move(result_value));
  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeDate(
    v8::Local<v8::Date> value, v8::Local<v8::Context> context) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();
  result->setString("type", protocol::Runtime::WebDriverValue::TypeEnum::Date);

  std::unique_ptr<protocol::Value> date_description =
      DescriptionForDate(context, value.As<v8::Date>());

  result->setValue("value", std::move(date_description));
  return result;
}

std::unique_ptr<protocol::Value> SerializeArrayValue(
    v8::Local<v8::Array> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<protocol::ListValue> result = protocol::ListValue::create();
  uint32_t length = value->Length();
  result->reserve(length);
  for (uint32_t i = 0; i < length; i++) {
    v8::Local<v8::Value> element_value;
    bool success = value->Get(context, i).ToLocal(&element_value);
    DCHECK(success);
    USE(success);

    std::unique_ptr<protocol::Value> element_protocol_value =
        SerializeRecursively(element_value, context, max_depth,
                             internal_id_tracker);

    result->pushValue(std::move(element_protocol_value));
  }
  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeArray(
    v8::Local<v8::Array> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();
  result->setString("type", protocol::Runtime::WebDriverValue::TypeEnum::Array);

  if (!internal_id_tracker->SetInternalIdIfNeeded_Track_GetIsKnown(
          value, result.get())) {
    if (max_depth > 0) {
      result->setValue("value", SerializeArrayValue(value, context, max_depth,
                                                    internal_id_tracker));
    }
  }

  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeMap(
    v8::Local<v8::Map> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();
  result->setString("type", protocol::Runtime::WebDriverValue::TypeEnum::Map);

  if (!internal_id_tracker->SetInternalIdIfNeeded_Track_GetIsKnown(
          value, result.get())) {
    if (max_depth > 0) {
      std::unique_ptr<protocol::ListValue> result_value =
          protocol::ListValue::create();

      v8::Local<v8::Array> properties_and_values = value->AsArray();

      uint32_t length = properties_and_values->Length();
      result_value->reserve(length);
      for (uint32_t i = 0; i < length; i += 2) {
        v8::Local<v8::Value> key_value, property_value;
        std::unique_ptr<protocol::Value> key_protocol_value,
            property_protocol_value;

        bool success =
            properties_and_values->Get(context, i).ToLocal(&key_value);
        DCHECK(success);
        success =
            properties_and_values->Get(context, i + 1).ToLocal(&property_value);
        DCHECK(success);
        USE(success);

        if (key_value->IsString()) {
          key_protocol_value = protocol::StringValue::create(toProtocolString(
              context->GetIsolate(), key_value.As<v8::String>()));
        } else {
          key_protocol_value = SerializeRecursively(
              key_value, context, max_depth, internal_id_tracker);
        }

        property_protocol_value = SerializeRecursively(
            property_value, context, max_depth, internal_id_tracker);

        std::unique_ptr<protocol::ListValue> key_value_list =
            protocol::ListValue::create();

        key_value_list->pushValue(std::move(key_protocol_value));
        key_value_list->pushValue(std::move(property_protocol_value));

        result_value->pushValue(std::move(key_value_list));
      }
      result->setValue("value", std::move(result_value));
    }
  }

  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeSet(
    v8::Local<v8::Set> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();
  result->setString("type", protocol::Runtime::WebDriverValue::TypeEnum::Set);

  if (!internal_id_tracker->SetInternalIdIfNeeded_Track_GetIsKnown(
          value, result.get())) {
    if (max_depth > 0) {
      result->setValue("value",
                       SerializeArrayValue(value->AsArray(), context, max_depth,
                                           internal_id_tracker));
    }
  }
  return result;
}

std::unique_ptr<protocol::Value> SerializeObjectValue(
    v8::Local<v8::Object> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<protocol::ListValue> result = protocol::ListValue::create();
  // Iterate through object's properties.
  v8::Local<v8::Array> property_names;
  bool success = value->GetOwnPropertyNames(context).ToLocal(&property_names);
  DCHECK(success);

  uint32_t length = property_names->Length();
  result->reserve(length);
  for (uint32_t i = 0; i < length; i++) {
    v8::Local<v8::Value> key_value, property_value;
    std::unique_ptr<protocol::Value> key_protocol_value,
        property_protocol_value;

    success = property_names->Get(context, i).ToLocal(&key_value);
    DCHECK(success);

    if (key_value->IsString()) {
      v8::Maybe<bool> hasRealNamedProperty =
          value->HasRealNamedProperty(context, key_value.As<v8::String>());
      // Don't access properties with interceptors.
      if (hasRealNamedProperty.IsNothing() ||
          !hasRealNamedProperty.FromJust()) {
        continue;
      }
      key_protocol_value = protocol::StringValue::create(
          toProtocolString(context->GetIsolate(), key_value.As<v8::String>()));
    } else {
      key_protocol_value = SerializeRecursively(key_value, context, max_depth,
                                                internal_id_tracker);
    }

    success = value->Get(context, key_value).ToLocal(&property_value);
    DCHECK(success);
    USE(success);

    property_protocol_value = SerializeRecursively(
        property_value, context, max_depth, internal_id_tracker);

    std::unique_ptr<protocol::ListValue> key_value_list =
        protocol::ListValue::create();

    key_value_list->pushValue(std::move(key_protocol_value));
    key_value_list->pushValue(std::move(property_protocol_value));

    result->pushValue(std::move(key_value_list));
  }

  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeObject(
    v8::Local<v8::Object> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();
  result->setString("type",
                    protocol::Runtime::WebDriverValue::TypeEnum::Object);

  if (!internal_id_tracker->SetInternalIdIfNeeded_Track_GetIsKnown(
          value, result.get())) {
    if (max_depth > 0) {
      result->setValue("value",
                       SerializeObjectValue(value.As<v8::Object>(), context,
                                            max_depth, internal_id_tracker));
    }
  }
  return result;
}
}  // namespace

std::unique_ptr<protocol::DictionaryValue> V8DeepSerializer::serializeV8Value(
    v8::Local<v8::Object> value, v8::Local<v8::Context> context, int max_depth,
    V8InternalIdTracker* internal_id_tracker) {
  // TODO(sadym): add `internal_id_tracker` to all the types.
  if (value->IsArray()) {
    return SerializeArray(value.As<v8::Array>(), context, max_depth,
                          internal_id_tracker);
  }
  if (value->IsRegExp()) {
    return SerializeRegexp(value.As<v8::RegExp>(), context);
  }
  if (value->IsDate()) {
    return SerializeDate(value.As<v8::Date>(), context);
  }
  if (value->IsMap()) {
    return SerializeMap(value.As<v8::Map>(), context, max_depth,
                        internal_id_tracker);
  }
  if (value->IsSet()) {
    return SerializeSet(value.As<v8::Set>(), context, max_depth,
                        internal_id_tracker);
  }
  if (value->IsWeakMap()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Weakmap);
    return result;
  }
  if (value->IsWeakSet()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Weakset);
    return result;
  }
  if (value->IsNativeError()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Error);
    return result;
  }
  if (value->IsProxy()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Proxy);
    return result;
  }
  if (value->IsPromise()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Promise);
    return result;
  }
  if (value->IsTypedArray()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Typedarray);
    return result;
  }
  if (value->IsArrayBuffer()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Arraybuffer);
    return result;
  }
  if (value->IsFunction()) {
    std::unique_ptr<protocol::DictionaryValue> result =
        protocol::DictionaryValue::create();
    result->setString("type",
                      protocol::Runtime::WebDriverValue::TypeEnum::Function);
    return result;
  }

  // Serialize as an Object.
  return SerializeObject(value.As<v8::Object>(), context, max_depth,
                         internal_id_tracker);
}

}  // namespace v8_inspector
