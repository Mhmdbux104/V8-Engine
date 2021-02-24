// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_
#define V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_

namespace v8 {
namespace internal {

class Context;

template<typename T>
class Handle;

class WebSnapshotSerializer {
public:
static bool TakeWebSnapshot(v8::Isolate* isolate, v8::Local<v8::Context> context);
private:
bool SerializeMap(Handle<Map> map, Isolate* isolate);
bool SerializeObject(Handle<JSReceiver> object, Isolate* isolate);
static bool Reserve(size_t length, uint8_t*& buffer, size_t buffer_size, size_t& buffer_capacity);

uint8_t* map_data_ = nullptr;
size_t map_data_size_ = 0;
size_t map_data_capacity_ = 0;
//uint8_t* object_data_ = nullptr;
//size_t object_data_size = 0;
//size_t object_data_capacity_ = 0;
};

}} // namespace v8::internal




#endif  // V8_WEB_SNAPSHOT_WEB_SNAPSHOT_SERIALIZER_H_