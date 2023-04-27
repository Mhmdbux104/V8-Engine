// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-serialization-duplicate-tracker.h"

#include "src/base/logging.h"
#include "v8-external.h"

namespace v8_inspector {

std::unique_ptr<protocol::DictionaryValue>
V8SerializationDuplicateTracker::LinkExistingOrCreate(
    v8::Local<v8::Value> v8_value, bool* isKnown) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();

  protocol::DictionaryValue* maybeKnownSerializedValue =
      FindKnownSerializedValue(v8_value);

  if (maybeKnownSerializedValue == nullptr) {
    *isKnown = false;
    // Keep reference to the serialized value, so that `weakLocalObjectId` can
    // be set later.
    SetKnownSerializedValue(v8_value, result.get());
  } else {
    *isKnown = true;

    String16 type;
    maybeKnownSerializedValue->getString("type", &type);
    result->setString("type", type);

    int weakLocalObjectId;
    // If `maybeKnownSerializedValue` has no `weakLocalObjectId` yet, it's need
    // to be set.
    if (!maybeKnownSerializedValue->getInteger("weakLocalObjectId",
                                               &weakLocalObjectId)) {
      weakLocalObjectId = m_counter++;
      maybeKnownSerializedValue->setInteger("weakLocalObjectId",
                                            weakLocalObjectId);
    }
    result->setInteger("weakLocalObjectId", weakLocalObjectId);
  }

  return result;
}

void V8SerializationDuplicateTracker::SetKnownSerializedValue(
    v8::Local<v8::Value> v8_value,
    protocol::DictionaryValue* serialized_value) {
  v8::MaybeLocal<v8::Map> maybe_hashTable = m_hashTable->Set(
      m_context, v8_value,
      v8::External::New(m_context->GetIsolate(), serialized_value));
  m_hashTable = maybe_hashTable.FromMaybe(m_hashTable);
}

protocol::DictionaryValue*
V8SerializationDuplicateTracker::FindKnownSerializedValue(
    v8::Local<v8::Value> v8_value) {
  v8::MaybeLocal<v8::Value> maybeKnownValue =
      m_hashTable->Get(m_context, v8_value);
  if (maybeKnownValue.IsEmpty() ||
      maybeKnownValue.ToLocalChecked()->IsUndefined())
    return nullptr;

  return static_cast<protocol::DictionaryValue*>(
      maybeKnownValue.ToLocalChecked().As<v8::External>()->Value());
}

V8SerializationDuplicateTracker::V8SerializationDuplicateTracker(
    v8::Local<v8::Context> context)
    : m_context(context),
      m_counter(1),
      m_hashTable(v8::Map::New(context->GetIsolate())) {}
}  // namespace v8_inspector
