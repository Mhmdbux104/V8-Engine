// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WEB_SNAPSHOT_WEB_SNAPSHOT_H_
#define V8_WEB_SNAPSHOT_WEB_SNAPSHOT_H_

#include <queue>
#include <vector>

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
  bool has_error() const { return error_message_ != nullptr; }

  const char* error_message() const { return error_message_; }

  void set_error_message(const char* error_message) {
    if (error_message_ == nullptr) {
      error_message_ = error_message;
    }
  }

 protected:
  explicit WebSnapshotSerializerDeserializer(Isolate* isolate)
      : isolate_(isolate) {}
  void Throw(const char* message);
  Isolate* isolate_;
  const char* error_message_ = nullptr;

 private:
  WebSnapshotSerializerDeserializer(const WebSnapshotSerializerDeserializer&) =
      delete;
  WebSnapshotSerializerDeserializer& operator=(
      const WebSnapshotSerializerDeserializer&) = delete;
};

class WebSnapshotSerializer : public WebSnapshotSerializerDeserializer {
 public:
  explicit WebSnapshotSerializer(v8::Isolate* isolate);
  ~WebSnapshotSerializer();

  bool TakeSnapshot(v8::Local<v8::Context> context,
                    const std::vector<std::string>& exports, uint8_t*& buffer,
                    size_t& buffer_size);

  // For inspecting the state after taking a snapshot.
  uint32_t string_count() const;
  uint32_t map_count() const;
  uint32_t function_count() const;
  uint32_t object_count() const;

 private:
  WebSnapshotSerializer(const WebSnapshotSerializer&) = delete;
  WebSnapshotSerializer& operator=(const WebSnapshotSerializer&) = delete;

  void WriteSnapshot(uint8_t*& buffer, size_t& buffer_size);

  // Returns true if the object was already in the map, false if it was added.
  bool InsertIntoIndexMap(ObjectCacheIndexMap& map, Handle<HeapObject> object,
                          uint32_t& id);

  void SerializeJSFunction(Handle<JSFunction> function, uint32_t& id);
  void SerializeJSObject(Handle<JSObject> object,
                         const std::string& export_name);
  void SerializeJSObject(Handle<JSObject> object, uint32_t& id);
  void SerializePendingJSObject(Handle<JSObject> object);
  void WriteValue(Handle<Object> object, ValueSerializer* serializer);
  void SerializeMap(Handle<Map> map, uint32_t& id);
  void SerializeString(Handle<String> string, uint32_t& id);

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

  std::queue<Handle<JSObject>> pending_objects_;
};

class WebSnapshotDeserializer : public WebSnapshotSerializerDeserializer {
 public:
  explicit WebSnapshotDeserializer(v8::Isolate* v8_isolate);
  bool UseWebSnapshot(uint8_t* data, size_t size);

  // For inspecting the state after taking a snapshot.
  size_t string_count() const { return strings_.size(); }
  size_t map_count() const { return maps_.size(); }
  size_t function_count() const { return functions_.size(); }
  size_t object_count() const { return objects_.size(); }

 private:
  WebSnapshotDeserializer(const WebSnapshotDeserializer&) = delete;
  WebSnapshotDeserializer& operator=(const WebSnapshotDeserializer&) = delete;

  void DeserializeStrings(uint8_t* data, size_t& ix, size_t size);
  void DeserializeMaps(uint8_t* data, size_t& ix, size_t size);
  void DeserializeObjects(uint8_t* data, size_t& ix, size_t size);
  void DeserializeFunctions(uint8_t* data, size_t& ix, size_t size);
  void DeserializeExports(uint8_t* data, size_t& ix, size_t size);

  std::vector<Handle<String>> strings_;
  std::vector<Handle<Map>> maps_;
  std::vector<Handle<JSFunction>> functions_;
  std::vector<Handle<JSObject>> objects_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_WEB_SNAPSHOT_WEB_SNAPSHOT_H_
