// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INSPECTOR_V8_WEBDRIVER_SERIALIZER_H_
#define V8_INSPECTOR_V8_WEBDRIVER_SERIALIZER_H_

#include "include/v8-container.h"
#include "include/v8-context.h"
#include "include/v8-exception.h"
#include "include/v8-regexp.h"
#include "src/base/vector.h"
#include "src/debug/debug-interface.h"
#include "src/inspector/protocol/Runtime.h"
#include "src/inspector/v8-value-utils.h"

namespace v8_inspector {

class V8InternalIdTracker {
 public:
  V8_EXPORT std::unique_ptr<protocol::DictionaryValue> LinkExistingOrCreate(
      v8::Local<v8::Value> v8_value, bool& isKnown);

  V8_EXPORT explicit V8InternalIdTracker(v8::Local<v8::Context> context);

 private:
  v8::Local<v8::Context> m_context;
  v8::Isolate* m_isolate;
  v8::Local<v8::debug::EphemeronTable> m_hashTable;
  int m_counter;
  std::vector<protocol::DictionaryValue*> m_known_values;

  V8_EXPORT protocol::DictionaryValue* FindKnownSerializedValue(
      v8::Local<v8::Value> v8_value);

  V8_EXPORT void SetKnownSerializedValue(
      v8::Local<v8::Value> v8_value,
      protocol::DictionaryValue* serialized_value);
};

class V8DeepSerializer {
 public:
  static std::unique_ptr<protocol::DictionaryValue> serializeV8Value(
      v8::Local<v8::Object> value, v8::Local<v8::Context> context,
      int max_depth, V8InternalIdTracker* internal_id_tracker,
      std::unique_ptr<protocol::DictionaryValue> result);

  V8_EXPORT explicit V8DeepSerializer(v8::Isolate* isolate);
};

}  // namespace v8_inspector

#endif  // V8_INSPECTOR_V8_WEBDRIVER_SERIALIZER_H_
