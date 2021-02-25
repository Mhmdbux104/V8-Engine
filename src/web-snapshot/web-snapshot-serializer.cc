// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/web-snapshot/web-snapshot-serializer.h"

#include <stdio.h>  // FIXME

#include <limits>

#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/base/platform/wrappers.h"
#include "src/handles/handles.h"
#include "src/objects/contexts.h"
#include "src/objects/script.h"
#include "src/objects/value-serializer.h"

namespace v8 {
namespace internal {

enum Type : uint8_t { STRING, OBJECT };

bool WebSnapshotSerializer::TakeWebSnapshot(v8::Isolate* v8_isolate,
                                            v8::Local<v8::Context> context,
                                            uint8_t*& buffer,
                                            size_t& buffer_size) {
  // FIXME: don't hard-code the name, also fail gracefully when not found.
  v8::ScriptCompiler::Source source(
      v8::String::NewFromUtf8Literal(v8_isolate, "foo"));
  auto script = ScriptCompiler::Compile(context, &source).ToLocalChecked();
  auto v8_object =
      script->Run(context).ToLocalChecked()->ToObject(context).ToLocalChecked();

  v8::internal::Isolate* isolate =
      reinterpret_cast<v8::internal::Isolate*>(v8_isolate);
  auto object = Handle<JSObject>::cast(Utils::OpenHandle(*v8_object));

  WebSnapshotSerializer serializer(isolate);
  return serializer.Serialize(object, buffer, buffer_size);
}

WebSnapshotSerializer::WebSnapshotSerializer(Isolate* isolate)
    : map_serializer_(new ValueSerializer(isolate, nullptr)),
      string_serializer_(new ValueSerializer(isolate, nullptr)),
      object_serializer_(new ValueSerializer(isolate, nullptr)),
      isolate_(isolate) {}

bool WebSnapshotSerializer::Serialize(Handle<JSObject> object, uint8_t*& buffer,
                                      size_t& buffer_size) {
  uint32_t index;
  if (!SerializeJSObject(object, &index)) {
    return false;
  }
  // Write end sentinels.
  string_serializer_->WriteUint32(0);
  map_serializer_->WriteUint32(0);

  buffer_size = string_serializer_->buffer_size_ +
                map_serializer_->buffer_size_ +
                object_serializer_->buffer_size_;
  buffer = reinterpret_cast<uint8_t*>(base::Malloc(buffer_size));
  if (!buffer) {
    Throw("Web snapshots: out of memory");
    return false;
  }
  size_t ix = 0;
  memcpy(&buffer[ix], string_serializer_->buffer_,
         string_serializer_->buffer_size_);
  ix += string_serializer_->buffer_size_;
  memcpy(&buffer[ix], map_serializer_->buffer_, map_serializer_->buffer_size_);
  ix += map_serializer_->buffer_size_;
  memcpy(&buffer[ix], object_serializer_->buffer_,
         object_serializer_->buffer_size_);
  return true;
}

bool WebSnapshotSerializer::SerializeJSObject(Handle<JSObject> object,
                                              uint32_t* id) {
  auto it = object_indices_.find(object);
  if (it != object_indices_.end()) {
    *id = it->second;
    return true;
  }
  // FIXME: too many objects?
  *id = static_cast<uint32_t>(object_indices_.size());
  object_indices_[object] = *id;

  Handle<Map> map(object->map(), isolate_);
  uint32_t map_id;
  if (!SerializeMap(map, &map_id)) {
    return false;
  }

  if (*map != object->map()) {
    Throw("Web snapshot failed: map changed");
    return false;
  }

  object_serializer_->WriteUint32(map_id);
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    FieldIndex field_index = FieldIndex::ForDescriptor(*map, i);
    Handle<Object> value =
        JSObject::FastPropertyAt(object, details.representation(), field_index);
    WriteValue(value);
  }
  // FIXME: Write map ID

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

bool WebSnapshotSerializer::SerializeMap(Handle<Map> map, uint32_t* id) {
  auto it = map_indices_.find(map);
  if (it != map_indices_.end()) {
    *id = it->second;
    return true;
  }
  // FIXME: too many maps?
  *id = static_cast<uint32_t>(map_indices_.size());
  map_indices_[map] = *id;

  std::vector<uint32_t> string_indices;
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    Handle<Name> key(map->instance_descriptors(kRelaxedLoad).GetKey(i),
                     isolate_);
    if (!key->IsString()) {
      Throw("Web snapshot failed: key is not a string");
      return false;
    }

    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    if (details.IsDontEnum()) {
      Throw("Web snapshot failed: non-enumerable properties not supported");
    }

    if (details.location() != kField) {
      Throw(
          "Web snapshot failed: properties which are not fields not supported");
    }

    uint32_t string_index;
    if (!SerializeString(Handle<String>::cast(key), &string_index)) {
      return false;
    }

    string_indices.push_back(string_index);
  }
  // FIXME: should be ok because of the map size limitation
  map_serializer_->WriteUint32(static_cast<uint32_t>(string_indices.size()));
  // FIXME: write other attributes than the string
  for (auto i : string_indices) {
    map_serializer_->WriteUint32(i);
  }
  return true;
}

bool WebSnapshotSerializer::WriteValue(Handle<Object> object) {
  // FIXME: also allow writing values in-line (how to decide when?)
  uint32_t index;
  if (object->IsSmi()) {
    // FIXME: implement
    UNREACHABLE();
  }

  DCHECK(object->IsHeapObject());
  switch (HeapObject::cast(*object).map().instance_type()) {
    case ODDBALL_TYPE:
      // FIXME: implement
      UNREACHABLE();
    case HEAP_NUMBER_TYPE:
      // FIXME: implement
      UNREACHABLE();
    case BIGINT_TYPE:
      // FIXME: implement
      UNREACHABLE();
    case JS_TYPED_ARRAY_TYPE:
    case JS_DATA_VIEW_TYPE: {
      // FIXME: implement
      UNREACHABLE();
    }
    default:
      if (object->IsString()) {
        SerializeString(Handle<String>::cast(object), &index);
        object_serializer_->WriteUint32(Type::STRING);
        object_serializer_->WriteUint32(index);
        return true;
      } else if (object->IsJSObject()) {
        SerializeJSObject(Handle<JSObject>::cast(object), &index);
        object_serializer_->WriteUint32(Type::OBJECT);
        object_serializer_->WriteUint32(index);
        return true;
      } else {
        Throw("Web snapshot: Unsupported object");
      }
  }
  return false;
}

bool WebSnapshotSerializer::SerializeString(Handle<String> string,
                                            uint32_t* id) {
  auto it = string_indices_.find(string);
  if (it != string_indices_.end()) {
    *id = it->second;
    return true;
  }
  if (string_indices_.size() >= std::numeric_limits<size_t>::max()) {
    Throw("Web snapshot failed: too many strings");
  }
  *id = static_cast<uint32_t>(string_indices_.size());
  string_indices_[string] = *id;
  // FIXME: always write as UTF-8
  string = String::Flatten(isolate_, string);
  DisallowGarbageCollection no_gc;
  String::FlatContent flat = string->GetFlatContent(no_gc);
  DCHECK(flat.IsFlat());
  if (flat.IsOneByte()) {
    Vector<const uint8_t> chars = flat.ToOneByteVector();
    string_serializer_->WriteUint32(chars.length());
    string_serializer_->WriteRawBytes(chars.begin(),
                                      chars.length() * sizeof(uint8_t));
  } else if (flat.IsTwoByte()) {
    UNREACHABLE();  // FIXME: implement
  } else {
    UNREACHABLE();
  }
  return true;
}

void WebSnapshotSerializer::Throw(const char* message) {
  printf("throwing %s\n", message);
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
  v8_isolate->ThrowException(v8::Exception::Error(
      v8::String::NewFromUtf8(v8_isolate, message).ToLocalChecked()));
}

/*
bool WebSnapshotSerializer::Reserve(size_t length, uint8_t*& buffer, size_t
buffer_size, size_t& buffer_capacity) { size_t requested_capacity = buffer_size
+ length; if (requested_capacity <= buffer_capacity) { return true;
  }

  void* new_buffer = base::Realloc(buffer, requested_capacity);
  if (!new_buffer) {
    return false;
  }
  buffer = reinterpret_cast<uint8_t*>(new_buffer);
  buffer_capacity = requested_capacity;
  return true;
}
*/

}  // namespace internal
}  // namespace v8
