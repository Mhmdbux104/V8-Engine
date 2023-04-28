// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-webdriver-serializer.h"

#include "include/v8-container.h"
#include "include/v8-context.h"
#include "include/v8-date.h"
#include "include/v8-exception.h"
#include "include/v8-regexp.h"
#include "src/inspector/protocol/Runtime.h"
#include "src/inspector/v8-serialization-duplicate-tracker.h"
#include "src/inspector/value-mirror.h"

namespace v8_inspector {

namespace {
using protocol::Response;
std::unique_ptr<protocol::Value> SerializeRecursively(
    v8::Local<v8::Value> value, v8::Local<v8::Context> context, int max_depth,
    V8SerializationDuplicateTracker& internal_id_tracker) {
  std::unique_ptr<ValueMirror> mirror = ValueMirror::create(context, value);
  return mirror->buildDeepSerializedValue(context, max_depth - 1,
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
    v8::Local<v8::RegExp> value, v8::Local<v8::Context> context,
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  result->setString("type",
                    protocol::Runtime::DeepSerializedValue::TypeEnum::Regexp);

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
    v8::Local<v8::Date> value, v8::Local<v8::Context> context,
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  result->setString("type",
                    protocol::Runtime::DeepSerializedValue::TypeEnum::Date);
  std::unique_ptr<protocol::Value> date_description =
      DescriptionForDate(context, value.As<v8::Date>());

  result->setValue("value", std::move(date_description));
  return result;
}

std::unique_ptr<protocol::Value> SerializeArrayValue(
    v8::Local<v8::Array> value, v8::Local<v8::Context> context, int max_depth,
    V8SerializationDuplicateTracker& internal_id_tracker) {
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
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  result->setString("type",
                    protocol::Runtime::DeepSerializedValue::TypeEnum::Array);

  if (max_depth > 0) {
    result->setValue("value", SerializeArrayValue(value, context, max_depth,
                                                  internal_id_tracker));
  }

  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeMap(
    v8::Local<v8::Map> value, v8::Local<v8::Context> context, int max_depth,
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  result->setString("type",
                    protocol::Runtime::DeepSerializedValue::TypeEnum::Map);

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

      bool success = properties_and_values->Get(context, i).ToLocal(&key_value);
      DCHECK(success);
      success =
          properties_and_values->Get(context, i + 1).ToLocal(&property_value);
      DCHECK(success);
      USE(success);

      if (key_value->IsString()) {
        key_protocol_value = protocol::StringValue::create(toProtocolString(
            context->GetIsolate(), key_value.As<v8::String>()));
      } else {
        key_protocol_value = SerializeRecursively(key_value, context, max_depth,
                                                  internal_id_tracker);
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

  return result;
}

std::unique_ptr<protocol::DictionaryValue> SerializeSet(
    v8::Local<v8::Set> value, v8::Local<v8::Context> context, int max_depth,
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  result->setString("type",
                    protocol::Runtime::DeepSerializedValue::TypeEnum::Set);

  if (max_depth > 0) {
    result->setValue("value",
                     SerializeArrayValue(value->AsArray(), context, max_depth,
                                         internal_id_tracker));
  }
  return result;
}

std::unique_ptr<protocol::Value> SerializeObjectValue(
    v8::Local<v8::Object> value, v8::Local<v8::Context> context, int max_depth,
    V8SerializationDuplicateTracker& internal_id_tracker) {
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
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  result->setString("type",
                    protocol::Runtime::DeepSerializedValue::TypeEnum::Object);

  if (max_depth > 0) {
    result->setValue("value",
                     SerializeObjectValue(value.As<v8::Object>(), context,
                                          max_depth, internal_id_tracker));
  }
  return result;
}
}  // namespace

std::unique_ptr<protocol::DictionaryValue>
V8WebDriverSerializer::serializeV8Value(
    v8::Local<v8::Object> value, v8::Local<v8::Context> context, int max_depth,
    V8SerializationDuplicateTracker& internal_id_tracker,
    std::unique_ptr<protocol::DictionaryValue> result) {
  if (value->IsArray()) {
    return SerializeArray(value.As<v8::Array>(), context, max_depth,
                          internal_id_tracker, std::move(result));
  }
  if (value->IsRegExp()) {
    return SerializeRegexp(value.As<v8::RegExp>(), context, internal_id_tracker,
                           std::move(result));
  }
  if (value->IsDate()) {
    return SerializeDate(value.As<v8::Date>(), context, internal_id_tracker,
                         std::move(result));
  }
  if (value->IsMap()) {
    return SerializeMap(value.As<v8::Map>(), context, max_depth,
                        internal_id_tracker, std::move(result));
  }
  if (value->IsSet()) {
    return SerializeSet(value.As<v8::Set>(), context, max_depth,
                        internal_id_tracker, std::move(result));
  }
  if (value->IsWeakMap()) {
    result->setString(
        "type", protocol::Runtime::DeepSerializedValue::TypeEnum::Weakmap);
    return result;
  }
  if (value->IsWeakSet()) {
    result->setString(
        "type", protocol::Runtime::DeepSerializedValue::TypeEnum::Weakset);
    return result;
  }
  if (value->IsNativeError()) {
    result->setString("type",
                      protocol::Runtime::DeepSerializedValue::TypeEnum::Error);
    return result;
  }
  if (value->IsProxy()) {
    result->setString("type",
                      protocol::Runtime::DeepSerializedValue::TypeEnum::Proxy);
    return result;
  }
  if (value->IsPromise()) {
    result->setString(
        "type", protocol::Runtime::DeepSerializedValue::TypeEnum::Promise);
    return result;
  }
  if (value->IsTypedArray()) {
    result->setString(
        "type", protocol::Runtime::DeepSerializedValue::TypeEnum::Typedarray);
    return result;
  }
  if (value->IsArrayBuffer()) {
    result->setString(
        "type", protocol::Runtime::DeepSerializedValue::TypeEnum::Arraybuffer);
    return result;
  }
  if (value->IsFunction()) {
    result->setString(
        "type", protocol::Runtime::DeepSerializedValue::TypeEnum::Function);
    return result;
  }

  // Serialize as an Object.
  return SerializeObject(value.As<v8::Object>(), context, max_depth,
                         internal_id_tracker, std::move(result));
}

}  // namespace v8_inspector
