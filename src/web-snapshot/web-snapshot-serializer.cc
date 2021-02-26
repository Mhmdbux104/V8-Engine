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

enum ValueType : uint8_t { STRING, OBJECT };

void WebSnapshotSerializerDeserializer::Throw(const char* message) {
  printf("throwing %s\n", message);
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
  v8_isolate->ThrowException(v8::Exception::Error(
      v8::String::NewFromUtf8(v8_isolate, message).ToLocalChecked()));
}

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
    : WebSnapshotSerializerDeserializer(isolate),
      map_serializer_(new ValueSerializer(isolate, nullptr)),
      string_serializer_(new ValueSerializer(isolate, nullptr)),
      object_serializer_(new ValueSerializer(isolate, nullptr)) {}

bool WebSnapshotSerializer::Serialize(Handle<JSObject> object, uint8_t*& buffer,
                                      size_t& buffer_size) {
  uint32_t index;
  if (!SerializeJSObject(object, &index)) {
    return false;
  }

  ValueSerializer total_serializer(isolate_, nullptr);
  size_t needed_size = string_serializer_->buffer_size_ +
                       map_serializer_->buffer_size_ +
                       object_serializer_->buffer_size_ + 3 * sizeof(uint32_t);
  if (total_serializer.ExpandBuffer(needed_size).IsNothing()) {
    Throw("Web snapshots: out of memory");
    return false;
  }

  total_serializer.WriteUint32(static_cast<uint32_t>(string_indices_.size()));
  total_serializer.WriteRawBytes(string_serializer_->buffer_,
                                 string_serializer_->buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(map_indices_.size()));
  total_serializer.WriteRawBytes(map_serializer_->buffer_,
                                 map_serializer_->buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(object_indices_.size()));
  total_serializer.WriteRawBytes(object_serializer_->buffer_,
                                 object_serializer_->buffer_size_);

  auto result = total_serializer.Release();
  buffer = result.first;
  buffer_size = result.second;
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
        object_serializer_->WriteUint32(ValueType::STRING);
        object_serializer_->WriteUint32(index);
        return true;
      } else if (object->IsJSObject()) {
        // FIXME: recursion depth
        SerializeJSObject(Handle<JSObject>::cast(object), &index);
        object_serializer_->WriteUint32(ValueType::OBJECT);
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

bool WebSnapshotDeserializer::UseWebSnapshot(v8::Isolate* v8_isolate,
                                             uint8_t* data, size_t size) {
  auto isolate = reinterpret_cast<v8::internal::Isolate*>(v8_isolate);
  HandleScope scope(isolate);
  WebSnapshotDeserializer deserializer(isolate);
  size_t ix = 0;
  if (!deserializer.DeserializeStrings(data, ix, size)) {
    return false;
  }
  if (!deserializer.DeserializeMaps(data, ix, size)) {
    return false;
  }
  if (!deserializer.DeserializeJSObjects(data, ix, size)) {
    return false;
  }
  if (ix != size) {
    deserializer.Throw("Web snapshot: snapshot length mismatch");
    return false;
  }
  // FIXME: the root object has to be associated with a known name. Maybe the
  // name could be in the snapshot too.
  if (deserializer.objects_.size() == 0) {
    deserializer.Throw("Web snapshot: no objects");
    return false;
  }
  Handle<Object> exported = deserializer.objects_[0];

  Handle<String> name = isolate->factory()->NewStringFromAsciiChecked("foo");
  auto result =
      Object::SetProperty(isolate, isolate->global_object(), name, exported);
  USE(result);

  return true;
}

bool WebSnapshotDeserializer::DeserializeStrings(uint8_t* data, size_t& ix,
                                                 size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t string_count;
  if (!deserializer.ReadUint32(&string_count)) {
    Throw("malformed string table");
    return false;
  }
  for (size_t i = 0; i < string_count; ++i) {
    // FIXME: other string types
    MaybeHandle<String> maybe_string = deserializer.ReadOneByteString();
    Handle<String> string;
    if (!maybe_string.ToHandle(&string)) {
      Throw("malformed string");
      return false;
    }
    strings_.emplace_back(string);
  }
  ix = deserializer.position_ - data;
  return true;
}

bool WebSnapshotDeserializer::DeserializeMaps(uint8_t* data, size_t& ix,
                                              size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t map_count;
  if (!deserializer.ReadUint32(&map_count)) {
    Throw("Web snapshots: malformed shape table");
    return false;
  }
  for (size_t i = 0; i < map_count; ++i) {
    uint32_t property_count;
    if (!deserializer.ReadUint32(&property_count)) {
      Throw("Web snapshots: malformed shape");
      return false;
    }
    // FIXME: bounds check on property count

    Handle<DescriptorArray> descriptors =
        isolate_->factory()->NewDescriptorArray(0, property_count);
    for (size_t p = 0; p < property_count; ++p) {
      uint32_t string_index;
      if (!deserializer.ReadUint32(&string_index) ||
          string_index >= strings_.size()) {
        Throw("Web snapshots: malformed shape");
        return false;
      }
      Handle<String> key = strings_[string_index];
      if (!key->IsInternalizedString()) {
        key = isolate_->factory()->InternalizeString(key);
        strings_[string_index] = key;
      }

      // FIXME: what's the correct representation?
      Descriptor desc = Descriptor::DataField(
          isolate_, key, static_cast<int>(p), PropertyAttributes::NONE,
          Representation::None());
      descriptors->Append(&desc);
    }

    Handle<Map> map = isolate_->factory()->NewMap(
        JS_OBJECT_TYPE, JSObject::kHeaderSize * kTaggedSize, HOLEY_ELEMENTS, 0);
    map->InitializeDescriptors(isolate_, *descriptors);

    maps_.emplace_back(map);
  }
  ix = deserializer.position_ - data;
  return true;
}

bool WebSnapshotDeserializer::DeserializeJSObjects(uint8_t* data, size_t& ix,
                                                   size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t object_count;
  if (!deserializer.ReadUint32(&object_count)) {
    Throw("Web snapshots: malformed objects table");
    return false;
  }
  for (size_t i = 0; i < object_count; ++i) {
    uint32_t map_index;
    if (!deserializer.ReadUint32(&map_index) || map_index > maps_.size()) {
      Throw("Web snapshots: malformed object");
      return false;
    }
    Handle<Map> map = maps_[map_index];
    int no_properties = map->NumberOfOwnDescriptors();
    Handle<PropertyArray> property_array =
        isolate_->factory()->NewPropertyArray(no_properties);
    Handle<JSObject> object = isolate_->factory()->NewJSObjectFromMap(map);
    for (int i = 0; i < no_properties; ++i) {
      Handle<Object> value;
      uint32_t value_type;
      if (!deserializer.ReadUint32(&value_type)) {
        Throw("Web snapshots: malformed object property");
        return false;
      }
      switch (value_type) {
        case ValueType::STRING: {
          uint32_t string_index;
          if (!deserializer.ReadUint32(&string_index) ||
              string_index > strings_.size()) {
            Throw("Web snapshots: malformed object property");
            return false;
          }
          value = strings_[string_index];
          break;
        }
        case ValueType::OBJECT:
          UNREACHABLE();
          break;
        default:
          Throw("Web snapshots: unsupported value type");
          return false;
      }
      property_array->set(i, *value);
    }
    object->set_raw_properties_or_hash(*property_array);
    objects_.emplace_back(object);
  }
  ix = deserializer.position_ - data;
  return true;
}

}  // namespace internal
}  // namespace v8
