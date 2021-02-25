// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_
#define V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_

#include <unordered_map>

#include "src/handles/handles.h"

namespace v8 {

class Context;
class Isolate;

template <typename T>
class Local;

namespace internal {

class Context;
class Map;
class Object;
class String;
class ValueSerializer;

class WebSnapshotSerializer {
 public:
  static bool TakeWebSnapshot(v8::Isolate* isolate,
                              v8::Local<v8::Context> context, uint8_t*& buffer,
                              size_t& buffer_size);

 private:
  explicit WebSnapshotSerializer(Isolate* isolate);
  bool Serialize(Handle<JSObject> object, uint8_t*& buffer,
                 size_t& buffer_size);
  void Throw(const char* message);
  bool SerializeJSObject(Handle<JSObject> object, uint32_t* id);
  bool WriteValue(Handle<Object> object);
  bool SerializeMap(Handle<Map> map, uint32_t* id);
  bool SerializeString(Handle<String> string, uint32_t* id);

  // static bool Reserve(size_t length, uint8_t*& buffer, size_t buffer_size,
  // size_t& buffer_capacity);

  std::unique_ptr<ValueSerializer> map_serializer_;
  std::unique_ptr<ValueSerializer> string_serializer_;
  std::unique_ptr<ValueSerializer> object_serializer_;

  std::unordered_map<Handle<Map>, uint32_t, Handle<HeapObject>::hash,
                     Handle<HeapObject>::equal_to>
      map_indices_;
  std::unordered_map<Handle<String>, uint32_t, Handle<String>::hash,
                     Handle<String>::equal_to>
      string_indices_;
  std::unordered_map<Handle<JSObject>, uint32_t, Handle<JSObject>::hash,
                     Handle<JSObject>::equal_to>
      object_indices_;
  Isolate* isolate_;
  // uint8_t* map_data_ = nullptr;
  // size_t map_data_size_ = 0;
  // size_t map_data_capacity_ = 0;
  // uint8_t* object_data_ = nullptr;
  // size_t object_data_size = 0;
  // size_t object_data_capacity_ = 0;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_
