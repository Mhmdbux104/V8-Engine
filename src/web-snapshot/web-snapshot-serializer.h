// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_
#define V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_

#include "src/handles/handles.h"
#include "src/snapshot/serializer.h"  // For ObjectCacheIndexMap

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

class WebSnapshotSerializerDeserializer {
 public:
  WebSnapshotSerializerDeserializer(const WebSnapshotSerializerDeserializer&) =
      delete;
  WebSnapshotSerializerDeserializer& operator=(
      const WebSnapshotSerializerDeserializer&) = delete;

 protected:
  explicit WebSnapshotSerializerDeserializer(Isolate* isolate)
      : isolate_(isolate) {}
  void Throw(const char* message);
  Isolate* isolate_;
  bool has_error_ = false;
};

class WebSnapshotSerializer : public WebSnapshotSerializerDeserializer {
 public:
  static bool TakeWebSnapshot(v8::Isolate* isolate,
                              v8::Local<v8::Context> context,
                              const std::vector<std::string>& exports,
                              uint8_t*& buffer, size_t& buffer_size);

  WebSnapshotSerializer(const WebSnapshotSerializer&) = delete;
  WebSnapshotSerializer& operator=(const WebSnapshotSerializer&) = delete;

 private:
  explicit WebSnapshotSerializer(Isolate* isolate);
  bool WriteSnapshot(uint8_t*& buffer, size_t& buffer_size);

  // FIXME: id as ref
  bool InsertIntoIndexMap(ObjectCacheIndexMap& map, Handle<HeapObject> object,
                          uint32_t* id);

  bool SerializeJSFunction(Handle<JSFunction> function, uint32_t* id);
  bool SerializeJSObject(Handle<JSObject> object,
                         const std::string& export_name);
  bool SerializeJSObject(Handle<JSObject> object, uint32_t* id);
  bool EnsureSerialized(Handle<Object> object);
  bool WriteValue(Handle<Object> object, ValueSerializer* serializer);
  bool SerializeMap(Handle<Map> map, uint32_t* id);
  bool SerializeString(Handle<String> string, uint32_t* id);

  std::unique_ptr<ValueSerializer> map_serializer_;
  std::unique_ptr<ValueSerializer> string_serializer_;
  std::unique_ptr<ValueSerializer> object_serializer_;
  std::unique_ptr<ValueSerializer> function_serializer_;
  std::unique_ptr<ValueSerializer> export_serializer_;

  ObjectCacheIndexMap string_indices_;
  ObjectCacheIndexMap map_indices_;
  ObjectCacheIndexMap object_indices_;
  ObjectCacheIndexMap function_indices_;
  size_t export_count_ = 0;
};

class WebSnapshotDeserializer : public WebSnapshotSerializerDeserializer {
 public:
  static bool UseWebSnapshot(v8::Isolate* v8_isolate, uint8_t* data,
                             size_t size);

  WebSnapshotDeserializer(const WebSnapshotDeserializer&) = delete;
  WebSnapshotDeserializer& operator=(const WebSnapshotDeserializer&) = delete;

 private:
  explicit WebSnapshotDeserializer(Isolate* isolate)
      : WebSnapshotSerializerDeserializer(isolate) {}

  bool DeserializeStrings(uint8_t* data, size_t& ix, size_t size);
  bool DeserializeMaps(uint8_t* data, size_t& ix, size_t size);
  bool DeserializeObjects(uint8_t* data, size_t& ix, size_t size);
  bool DeserializeFunctions(uint8_t* data, size_t& ix, size_t size);
  bool DeserializeExports(uint8_t* data, size_t& ix, size_t size);

  std::vector<Handle<String>> strings_;
  std::vector<Handle<Map>> maps_;
  std::vector<Handle<JSFunction>> functions_;
  std::vector<Handle<JSObject>> objects_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_
