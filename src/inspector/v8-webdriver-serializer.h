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
#include "src/inspector/string-16.h"
#include "src/inspector/v8-value-utils.h"

namespace v8_inspector {

class V8InternalIdTracker {
 public:
  // If the value wasn't met yet, stores value in the `known` map.
  // If the already known, returns sets current and originally met
  // `protocol_value->internalId` to InternalId unique to the value.
  V8_EXPORT bool SetInternalIdIfNeeded_Track_GetIsKnown(
      v8::Local<v8::Value> v8_value, protocol::DictionaryValue* protocol_value);

  V8_EXPORT explicit V8InternalIdTracker(v8::Local<v8::Context> context);

 private:
  v8::Local<v8::Context> m_context;
  v8::Isolate* m_isolate;
  v8::Local<v8::debug::EphemeronTable> m_hashTable;
  int m_counter;
  std::vector<protocol::DictionaryValue*> m_known_values;
};

class V8DeepSerializer {
 public:
  static std::unique_ptr<protocol::DictionaryValue> serializeV8Value(
      v8::Local<v8::Object> value, v8::Local<v8::Context> context,
      int max_depth, V8InternalIdTracker* internal_id_tracker);

  V8_EXPORT explicit V8DeepSerializer(v8::Isolate* isolate);
};

}  // namespace v8_inspector

#endif  // V8_INSPECTOR_V8_WEBDRIVER_SERIALIZER_H_
