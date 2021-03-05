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

// FIXME: only strict mode? e.g. forbid non-simple param lists for funcs

namespace v8 {
namespace internal {

enum ValueType : uint8_t { STRING_ID, OBJECT_ID, FUNCTION_ID };

void WebSnapshotSerializerDeserializer::Throw(const char* message) {
  printf("throwing %s\n", message);
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
  v8_isolate->ThrowException(v8::Exception::Error(
      v8::String::NewFromUtf8(v8_isolate, message).ToLocalChecked()));
  has_error_ = true;
}

bool WebSnapshotSerializer::TakeWebSnapshot(
    v8::Isolate* v8_isolate, v8::Local<v8::Context> context,
    const std::vector<std::string>& exports, uint8_t*& buffer,
    size_t& buffer_size) {
  v8::internal::Isolate* isolate =
      reinterpret_cast<v8::internal::Isolate*>(v8_isolate);
  WebSnapshotSerializer serializer(isolate);
  for (const std::string& export_name : exports) {
    v8::ScriptCompiler::Source source(
        v8::String::NewFromUtf8(v8_isolate, export_name.c_str(),
                                NewStringType::kNormal,
                                static_cast<int>(export_name.length()))
            .ToLocalChecked());
    auto script = ScriptCompiler::Compile(context, &source).ToLocalChecked();
    v8::MaybeLocal<v8::Value> script_result = script->Run(context);
    v8::Local<v8::Object> v8_object;
    if (script_result.IsEmpty() ||
        !script_result.ToLocalChecked()->ToObject(context).ToLocal(
            &v8_object)) {
      serializer.Throw("Web snapshot: exported object not found");
      return false;
    }

    auto object = Handle<JSObject>::cast(Utils::OpenHandle(*v8_object));

    if (!serializer.SerializeJSObject(object, export_name)) {
      return false;
    }
  }
  return serializer.WriteSnapshot(buffer, buffer_size);
}

WebSnapshotSerializer::WebSnapshotSerializer(Isolate* isolate)
    : WebSnapshotSerializerDeserializer(isolate),
      map_serializer_(new ValueSerializer(isolate, nullptr)),
      string_serializer_(new ValueSerializer(isolate, nullptr)),
      object_serializer_(new ValueSerializer(isolate, nullptr)),
      function_serializer_(new ValueSerializer(isolate, nullptr)),
      export_serializer_(new ValueSerializer(isolate, nullptr)),
      function_indices_(isolate_->factory()->NewOrderedHashMap()) {}

bool WebSnapshotSerializer::WriteSnapshot(uint8_t*& buffer,
                                          size_t& buffer_size) {
  if (has_error_) {
    return false;
  }
  // FIXME: does ValueSerializer know if it OOMed?
  ValueSerializer total_serializer(isolate_, nullptr);
  size_t needed_size =
      string_serializer_->buffer_size_ + map_serializer_->buffer_size_ +
      function_serializer_->buffer_size_ + object_serializer_->buffer_size_ +
      export_serializer_->buffer_size_ + 4 * sizeof(uint32_t);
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
  total_serializer.WriteUint32(
      static_cast<uint32_t>(function_indices_->NumberOfElements()));
  total_serializer.WriteRawBytes(function_serializer_->buffer_,
                                 function_serializer_->buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(object_indices_.size()));
  total_serializer.WriteRawBytes(object_serializer_->buffer_,
                                 object_serializer_->buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(export_count_));
  total_serializer.WriteRawBytes(export_serializer_->buffer_,
                                 export_serializer_->buffer_size_);

  auto result = total_serializer.Release();
  buffer = result.first;
  buffer_size = result.second;
  return true;
}

bool WebSnapshotSerializer::SerializeJSObject(Handle<JSObject> object,
                                              const std::string& export_name) {
  // FIXME: support UTF-8
  // FIXME: exported functions?
  ++export_count_;
  MaybeHandle<String> maybe_export_name_string =
      isolate_->factory()->NewStringFromOneByte(Vector<const uint8_t>(
          reinterpret_cast<const uint8_t*>(export_name.c_str()),
          static_cast<int>(export_name.length())));
  Handle<String> export_name_string;
  if (!maybe_export_name_string.ToHandle(&export_name_string)) {
    Throw("Web snapshot: invalid export name");
    return false;
  }

  uint32_t string_index;
  if (!SerializeString(export_name_string, &string_index)) {
    return false;
  }
  uint32_t object_index;
  if (!SerializeJSObject(object, &object_index)) {
    return false;
  }

  export_serializer_->WriteUint32(string_index);
  export_serializer_->WriteUint32(object_index);
  return true;
}

bool WebSnapshotSerializer::SerializeJSFunction(Handle<JSFunction> function,
                                                uint32_t* id) {
  InternalIndex index = function_indices_->FindEntry(isolate_, *function);
  if (index.is_found()) {
    *id = static_cast<uint32_t>(index.raw_value());
    return true;
  }
  // FIXME: too many functions?
  *id = static_cast<uint32_t>(function_indices_->NumberOfElements());

  function_indices_ = OrderedHashMap::Add(isolate_, function_indices_, function,
                                          handle(Smi::FromInt(*id), isolate_))
                          .ToHandleChecked();

  if (!function->shared().HasSourceCode()) {
    Throw("Web snapshot: function without source code");
    return false;
  }
  // FIXME: for inner functions, create a "substring" type in order to not
  // duplicate the strings.
  Handle<String> full_source(
      String::cast(Script::cast(function->shared().script()).source()),
      isolate_);
  int start = function->shared().StartPosition();
  int end = function->shared().EndPosition();
  Handle<String> source =
      isolate_->factory()->NewSubString(full_source, start, end);
  uint32_t source_index;
  // FIXME: source not internalized, so we might enter it twice?
  SerializeString(source, &source_index);
  function_serializer_->WriteUint32(source_index);

  // FIXME: support properties in functions. Maps will be a bit wonky? Or just
  // no maps.
  return true;
}

bool WebSnapshotSerializer::SerializeJSObject(Handle<JSObject> object,
                                              uint32_t* id) {
  DCHECK(!object->IsJSFunction());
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

  // Iterate the properties once to make sure everything's serialized. FIXME:
  // Don't iterate the map 3 times?
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    FieldIndex field_index = FieldIndex::ForDescriptor(*map, i);
    Handle<Object> value =
        JSObject::FastPropertyAt(object, details.representation(), field_index);
    EnsureSerialized(value);
  }

  object_serializer_->WriteUint32(map_id);

  for (InternalIndex i : map->IterateOwnDescriptors()) {
    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    FieldIndex field_index = FieldIndex::ForDescriptor(*map, i);
    Handle<Object> value =
        JSObject::FastPropertyAt(object, details.representation(), field_index);
    WriteValue(value, object_serializer_.get());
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
      return false;
    }

    if (details.location() != kField) {
      Throw(
          "Web snapshot failed: properties which are not fields not "
          "supported");
      return false;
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

bool WebSnapshotSerializer::EnsureSerialized(Handle<Object> object) {
  uint32_t index;
  if (object->IsSmi()) {
    return true;
  }

  DCHECK(object->IsHeapObject());
  switch (HeapObject::cast(*object).map().instance_type()) {
    case ODDBALL_TYPE:
      return true;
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
        return true;
      } else if (object->IsJSFunction()) {
        return SerializeJSFunction(Handle<JSFunction>::cast(object), &index);
      } else if (object->IsJSObject()) {
        // FIXME: recursion depth
        // FIXME: just do it once; reserve the indices first and then serialize.
        return SerializeJSObject(Handle<JSObject>::cast(object), &index);
      } else {
        Throw("Web snapshot: Unsupported object");
        return false;
      }
  }
  return false;
}

bool WebSnapshotSerializer::WriteValue(Handle<Object> object,
                                       ValueSerializer* serializer) {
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
        if (!SerializeString(Handle<String>::cast(object), &index)) {
          return false;
        }
        serializer->WriteUint32(ValueType::STRING_ID);
        serializer->WriteUint32(index);
        return true;
      } else if (object->IsJSFunction()) {
        // FIXME: recursion depth
        if (!SerializeJSFunction(Handle<JSFunction>::cast(object), &index)) {
          return false;
        }
        serializer->WriteUint32(ValueType::FUNCTION_ID);
        serializer->WriteUint32(index);
        return true;
      } else if (object->IsJSObject()) {
        // FIXME: recursion depth
        if (!SerializeJSObject(Handle<JSObject>::cast(object), &index)) {
          return false;
        }
        serializer->WriteUint32(ValueType::OBJECT_ID);
        serializer->WriteUint32(index);
        return true;
      } else {
        Throw("Web snapshot: Unsupported object");
        return false;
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
  base::ElapsedTimer timer;
  if (FLAG_trace_web_snapshot) {
    timer.Start();
  }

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
  if (!deserializer.DeserializeFunctions(data, ix, size)) {
    return false;
  }
  if (!deserializer.DeserializeObjects(data, ix, size)) {
    return false;
  }
  if (!deserializer.DeserializeExports(data, ix, size)) {
    return false;
  }
  if (ix != size) {
    deserializer.Throw("Web snapshot: snapshot length mismatch");
    return false;
  }

  if (FLAG_trace_web_snapshot) {
    double ms = timer.Elapsed().InMillisecondsF();
    PrintF("[Deserializing snapshot (%zu bytes) took %0.3f ms]\n", size, ms);
  }

  return true;

  // FIXME: verify objects if verification mode is on
}

bool WebSnapshotDeserializer::DeserializeStrings(uint8_t* data, size_t& ix,
                                                 size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("malformed string table");
    return false;
  }
  for (uint32_t i = 0; i < count; ++i) {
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
  for (uint32_t i = 0; i < map_count; ++i) {
    uint32_t property_count;
    if (!deserializer.ReadUint32(&property_count)) {
      Throw("Web snapshots: malformed shape");
      return false;
    }
    // FIXME: bounds check on property count

    Handle<DescriptorArray> descriptors =
        isolate_->factory()->NewDescriptorArray(0, property_count);
    for (uint32_t p = 0; p < property_count; ++p) {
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

      // Use the "none" representation until we see the first object having this
      // map. At that point, modify the representation.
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

bool WebSnapshotDeserializer::DeserializeObjects(uint8_t* data, size_t& ix,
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
    DescriptorArray descriptors = map->instance_descriptors(kRelaxedLoad);
    int no_properties = map->NumberOfOwnDescriptors();
    Handle<PropertyArray> property_array =
        isolate_->factory()->NewPropertyArray(no_properties);
    for (int i = 0; i < no_properties; ++i) {
      Handle<Object> value;
      uint32_t value_type;
      if (!deserializer.ReadUint32(&value_type)) {
        Throw("Web snapshots: malformed object property");
        return false;
      }
      Representation wanted_representation;
      switch (value_type) {
        case ValueType::STRING_ID: {
          uint32_t string_index;
          if (!deserializer.ReadUint32(&string_index) ||
              string_index >= strings_.size()) {
            Throw("Web snapshots: malformed object property");
            return false;
          }
          value = strings_[string_index];
          wanted_representation = Representation::Tagged();
          break;
        }
        case ValueType::OBJECT_ID:
          // FIXME: handle circular references too
          UNREACHABLE();
          break;
        case ValueType::FUNCTION_ID:
          // Functions have been deserialized already.
          uint32_t index;
          if (!deserializer.ReadUint32(&index) || index >= functions_.size()) {
            Throw("Web snapshots: malformed object property");
            return false;
          }
          value = functions_[index];
          wanted_representation = Representation::Tagged();
          break;
        default:
          Throw("Web snapshots: unsupported value type");
          return false;
      }
      // Read the representation from the map.
      PropertyDetails details = descriptors.GetDetails(InternalIndex(i));
      CHECK_EQ(details.location(), kField);
      CHECK_EQ(kData, details.kind());
      Representation r = details.representation();
      if (r.IsNone()) {
        // Switch over to wanted_representation.
        details = details.CopyWithRepresentation(wanted_representation);
        descriptors.SetDetails(InternalIndex(i), details);
      } else if (!r.Equals(wanted_representation)) {
        UNREACHABLE();
        // FIXME: implement
      }

      property_array->set(i, *value);
    }
    Handle<JSObject> object = isolate_->factory()->NewJSObjectFromMap(map);
    object->set_raw_properties_or_hash(*property_array);
    objects_.emplace_back(object);
  }
  ix = deserializer.position_ - data;
  return true;
}

bool WebSnapshotDeserializer::DeserializeFunctions(uint8_t* data, size_t& ix,
                                                   size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("Web snapshots: malformed function table");
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    uint32_t source_index;
    if (!deserializer.ReadUint32(&source_index) ||
        source_index > strings_.size()) {
      Throw("Web snapshots: malformed function");
      return false;
    }
    Handle<String> source = strings_[source_index];

    IncrementalStringBuilder builder(isolate_);
    builder.AppendCString("(function anonymous");
    builder.AppendString(source);
    builder.AppendCString(")");
    source = builder.Finish().ToHandleChecked();  // FIXME: error handling
    Handle<JSFunction> function_from_string =
        Compiler::GetFunctionFromString(
            handle(isolate_->context().native_context(), isolate_), source,
            ONLY_SINGLE_FUNCTION_LITERAL, kNoSourcePosition, false)
            .ToHandleChecked();  // FIXME: error handling
    Handle<Object> result =
        Execution::Call(isolate_, function_from_string,
                        isolate_->factory()->undefined_value(), 0, nullptr)
            .ToHandleChecked();
    // FIXME: error handling
    Handle<JSFunction> function = Handle<JSFunction>::cast(result);
    functions_.emplace_back(function);
    // FIXME: function kinds, functions with params, etc etc.
  }
  ix = deserializer.position_ - data;
  return true;
}

bool WebSnapshotDeserializer::DeserializeExports(uint8_t* data, size_t& ix,
                                                 size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("Web snaphot: malformed export table");
    return false;
  }
  for (uint32_t i = 0; i < count; ++i) {
    uint32_t string_index = 0, object_index = 0;
    if (!deserializer.ReadUint32(&string_index) ||
        string_index >= strings_.size() ||
        !deserializer.ReadUint32(&object_index) ||
        object_index >= objects_.size()) {
      Throw("Web snapshot: malformed export");
      return false;
    }
    Handle<String> export_name = strings_[string_index];
    Handle<Object> exported_object = objects_[object_index];

    auto result = Object::SetProperty(isolate_, isolate_->global_object(),
                                      export_name, exported_object);
    if (result.is_null()) {
      Throw("Setting global property failed");
      return false;
    }
  }

  ix = deserializer.position_ - data;
  return true;
}

}  // namespace internal
}  // namespace v8
