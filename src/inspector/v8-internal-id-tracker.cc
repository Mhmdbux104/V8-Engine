// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-internal-id-tracker.h"

namespace v8_inspector {

std::unique_ptr<protocol::DictionaryValue>
V8InternalIdTracker::LinkExistingOrCreate(v8::Local<v8::Value> v8_value,
                                          bool* isKnown) {
  std::unique_ptr<protocol::DictionaryValue> result =
      protocol::DictionaryValue::create();

  protocol::DictionaryValue* maybeKnownSerializedValue =
      this->FindKnownSerializedValue(v8_value);

  if (maybeKnownSerializedValue == nullptr) {
    *isKnown = false;
    // Keep reference to the serialized value, so that `internalId` can be set
    // later.
    this->SetKnownSerializedValue(v8_value, result.get());
  } else {
    *isKnown = true;

    String16 type;
    maybeKnownSerializedValue->getString("type", &type);
    result->setString("type", type);

    int internalId;
    // If `maybeKnownSerializedValue` has no `internalId` yet, it's need to be
    // set.
    if (!maybeKnownSerializedValue->getInteger("internalId", &internalId)) {
      internalId = this->m_counter;
      this->m_counter++;
      maybeKnownSerializedValue->setInteger("internalId", internalId);
    }
    result->setInteger("internalId", internalId);
  }

  return result;
}

void V8InternalIdTracker::SetKnownSerializedValue(
    v8::Local<v8::Value> v8_value,
    protocol::DictionaryValue* serialized_value) {
  this->m_known_values.push_back(serialized_value);
  size_t pos = this->m_known_values.size() - 1;

  this->m_hashTable = this->m_hashTable->Set(
      this->m_context->GetIsolate(), v8_value,
      v8::Integer::New(this->m_context->GetIsolate(), static_cast<int>(pos)));
}

protocol::DictionaryValue* V8InternalIdTracker::FindKnownSerializedValue(
    v8::Local<v8::Value> v8_value) {
  v8::MaybeLocal<v8::Value> maybeKnownValue =
      this->m_hashTable->Get(this->m_context->GetIsolate(), v8_value);
  if (maybeKnownValue.IsEmpty()) return nullptr;

  v8::Maybe<int32_t> maybeKnownObjectIndex =
      maybeKnownValue.ToLocalChecked()->Int32Value(this->m_context);
  if (maybeKnownObjectIndex.IsNothing()) return nullptr;

  int knownObjectIndex = maybeKnownObjectIndex.ToChecked();
  return this->m_known_values.at(knownObjectIndex);
}

V8InternalIdTracker::V8InternalIdTracker(v8::Local<v8::Context> context) {
  this->m_context = context;
  this->m_counter = 1;
  // Maps v8 value to corresponding serialized value's index in the
  // `m_known_values`.
  this->m_hashTable =
      v8::debug::EphemeronTable::New(this->m_context->GetIsolate());
  // Keeps references to all the serialized values so that `internalId` can be
  // set later on.
  this->m_known_values = std::vector<protocol::DictionaryValue*>();
}
}  // namespace v8_inspector
