// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdio.h> // FIXME

#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/base/platform/wrappers.h"
#include "src/handles/handles.h"
#include "src/objects/contexts.h"
#include "src/objects/script.h"
#include "src/web-snapshot/web-snapshot-serializer.h"

namespace v8 {
namespace internal {

namespace {

v8::Local<v8::Value> Throw(Isolate* isolate, const char* message) {
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
  return v8_isolate->ThrowException(v8::Exception::Error(
      v8::String::NewFromUtf8(v8_isolate, message).ToLocalChecked()));
}

}  // namespace

bool WebSnapshotSerializer::TakeWebSnapshot(v8::Isolate* v8_isolate, v8::Local<v8::Context> context) {
  // FIXME: don't hard-code the name, also fail gracefully when not found.
  v8::ScriptCompiler::Source source(v8::String::NewFromUtf8Literal(v8_isolate, "foo"));
  auto script = ScriptCompiler::Compile(context, &source).ToLocalChecked();
  auto v8_object = script->Run(context).ToLocalChecked()->ToObject(context).ToLocalChecked();

  v8::internal::Isolate* isolate = reinterpret_cast<v8::internal::Isolate*>(v8_isolate);
  auto object = Handle<JSReceiver>::cast(Utils::OpenHandle(*v8_object));

  WebSnapshotSerializer serializer;
  if (!serializer.SerializeObject(object, isolate)) {
    return false;
  }
  //value->Print();

  return true;
}

bool WebSnapshotSerializer::SerializeMap(Handle<Map> map, Isolate* isolate) {
  //uint32_t properties_written = 0;
  //bool map_changed = false;
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    Handle<Name> key(map->instance_descriptors(kRelaxedLoad).GetKey(i),
                     isolate);
    key->Print();
    if (!key->IsString()) {
      Throw(isolate, "Web snapshot failed: key is not a string");
      return false;
    }
    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    if (details.IsDontEnum()) continue;

    Reserve(1, map_data_, map_data_size_, map_data_capacity_);

  }
  return true;
}

bool WebSnapshotSerializer::SerializeObject(Handle<JSReceiver> object, Isolate* isolate) {
  Handle<Map> map(object->map(), isolate);
  if (!SerializeMap(map, isolate)) {
    return false;
  }

  if (*map != object->map()) {
    Throw(isolate, "Web snapshot failed: map changed");
    return false;
  }

    // FIXME: write property attributes
    /*Handle<Object> value;
    if (V8_LIKELY(!map_changed)) map_changed = *map != object->map();
    if (V8_LIKELY(!map_changed && details.location() == kField)) {
      DCHECK_EQ(kData, details.kind());
      FieldIndex field_index = FieldIndex::ForDescriptor(*map, i);
      value = JSObject::FastPropertyAt(object, details.representation(),
                                       field_index);
    } else {
      // This logic should essentially match WriteJSObjectPropertiesSlow.
      // If the property is no longer found, do not serialize it.
      // This could happen if a getter deleted the property.
      LookupIterator it(isolate_, object, key, LookupIterator::OWN);
      if (!it.IsFound()) continue;
      if (!Object::GetProperty(&it).ToHandle(&value)) return Nothing<bool>();
    }

    if (!WriteObject(key).FromMaybe(false) ||
        !WriteObject(value).FromMaybe(false)) {
      return Nothing<bool>();
    }*/
  return true;
}

bool WebSnapshotSerializer::Reserve(size_t length, uint8_t*& buffer, size_t buffer_size, size_t& buffer_capacity) {
  size_t requested_capacity = buffer_size + length;
  if (requested_capacity <= buffer_capacity) {
    return true;
  }

  void* new_buffer = base::Realloc(buffer, requested_capacity);
  if (!new_buffer) {
    return false;
  }
  buffer = reinterpret_cast<uint8_t*>(new_buffer);
  buffer_capacity = requested_capacity;
  return true;
}


}} // namespace v8::internal

