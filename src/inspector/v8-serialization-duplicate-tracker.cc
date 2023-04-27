// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-serialization-duplicate-tracker.h"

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
  m_knownValues.push_back(serialized_value);
  size_t pos = m_knownValues.size() - 1;

  m_hashTable = m_hashTable->Set(
      m_context->GetIsolate(), v8_value,
      v8::Integer::New(m_context->GetIsolate(), static_cast<int>(pos)));
}

protocol::DictionaryValue*
V8SerializationDuplicateTracker::FindKnownSerializedValue(
    v8::Local<v8::Value> v8_value) {
  v8::MaybeLocal<v8::Value> maybeKnownValue =
      m_hashTable->Get(m_context->GetIsolate(), v8_value);
  if (maybeKnownValue.IsEmpty()) return nullptr;

  v8::Maybe<int32_t> maybeKnownObjectIndex =
      maybeKnownValue.ToLocalChecked()->Int32Value(m_context);
  if (maybeKnownObjectIndex.IsNothing()) return nullptr;

  int knownObjectIndex = maybeKnownObjectIndex.ToChecked();
  return m_knownValues.at(knownObjectIndex);
}

V8SerializationDuplicateTracker::V8SerializationDuplicateTracker(
    v8::Local<v8::Context> context)
    : m_context(context),
      m_counter(1),
      m_hashTable(v8::debug::EphemeronTable::New(context->GetIsolate())) {}
}  // namespace v8_inspector
