// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/web-snapshot/web-snapshot.h"

#include <limits>

#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/base/platform/wrappers.h"
#include "src/handles/handles.h"
#include "src/objects/contexts.h"
#include "src/objects/script.h"

namespace v8 {
namespace internal {

void WebSnapshotSerializerDeserializer::Throw(const char* message) {
  if (error_message_ != nullptr) {
    return;
  }
  error_message_ = message;
  if (!isolate_->has_pending_exception()) {
    v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
    v8_isolate->ThrowException(v8::Exception::Error(
        v8::String::NewFromUtf8(v8_isolate, message).ToLocalChecked()));
  }
}

WebSnapshotSerializer::WebSnapshotSerializer(v8::Isolate* isolate)
    : WebSnapshotSerializerDeserializer(
          reinterpret_cast<v8::internal::Isolate*>(isolate)),
      string_serializer_(isolate_, nullptr),
      map_serializer_(isolate_, nullptr),
      context_serializer_(isolate_, nullptr),
      function_serializer_(isolate_, nullptr),
      object_serializer_(isolate_, nullptr),
      export_serializer_(isolate_, nullptr),
      string_ids_(isolate_->heap()),
      map_ids_(isolate_->heap()),
      context_ids_(isolate_->heap()),
      function_ids_(isolate_->heap()),
      object_ids_(isolate_->heap()) {}

WebSnapshotSerializer::~WebSnapshotSerializer() {}

bool WebSnapshotSerializer::TakeSnapshot(
    v8::Local<v8::Context> context, const std::vector<std::string>& exports,
    WebSnapshotData& data_out) {
  if (string_ids_.size() > 0) {
    Throw("Web snapshot: Can't reuse WebSnapshotSerializer");
    return false;
  }
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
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
      Throw("Web snapshot: Exported object not found");
      return false;
    }

    auto object = Handle<JSObject>::cast(Utils::OpenHandle(*v8_object));
    SerializeExport(object, export_name);
  }
  WriteSnapshot(data_out.buffer, data_out.buffer_size);
  return !has_error();
}

uint32_t WebSnapshotSerializer::string_count() const {
  return static_cast<uint32_t>(string_ids_.size());
}

uint32_t WebSnapshotSerializer::map_count() const {
  return static_cast<uint32_t>(map_ids_.size());
}

uint32_t WebSnapshotSerializer::function_count() const {
  return static_cast<uint32_t>(function_ids_.size());
}

uint32_t WebSnapshotSerializer::object_count() const {
  return static_cast<uint32_t>(object_ids_.size());
}

// Format (full snapshot):
// - String count
// - For each string:
//   - Serialized string
// - Shape count
// - For each shape:
//   - Serialized shape
// - Context count
// - For each context:
//   - Serialized context
// - Function count
// - For each function:
//   - Serialized function
// - Object count
// - For each object:
//   - Serialized object
// - Export count
// - For each export:
//   - Serialized export
void WebSnapshotSerializer::WriteSnapshot(uint8_t*& buffer,
                                          size_t& buffer_size) {
  while (!pending_objects_.empty()) {
    const Handle<JSObject>& object = pending_objects_.front();
    SerializePendingJSObject(object);
    pending_objects_.pop();
  }

  ValueSerializer total_serializer(isolate_, nullptr);
  size_t needed_size =
      string_serializer_.buffer_size_ + map_serializer_.buffer_size_ +
      context_serializer_.buffer_size_ + function_serializer_.buffer_size_ +
      object_serializer_.buffer_size_ + export_serializer_.buffer_size_ +
      5 * sizeof(uint32_t);
  if (total_serializer.ExpandBuffer(needed_size).IsNothing()) {
    Throw("Web snapshot: Out of memory");
    return;
  }

  total_serializer.WriteUint32(static_cast<uint32_t>(string_ids_.size()));
  total_serializer.WriteRawBytes(string_serializer_.buffer_,
                                 string_serializer_.buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(map_ids_.size()));
  total_serializer.WriteRawBytes(map_serializer_.buffer_,
                                 map_serializer_.buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(context_ids_.size()));
  total_serializer.WriteRawBytes(context_serializer_.buffer_,
                                 context_serializer_.buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(function_ids_.size()));  total_serializer.WriteRawBytes(function_serializer_.buffer_,
                                 function_serializer_.buffer_size_);
  total_serializer.WriteUint32(static_cast<uint32_t>(object_ids_.size()));
  total_serializer.WriteRawBytes(object_serializer_.buffer_,
                                 object_serializer_.buffer_size_);
  total_serializer.WriteUint32(export_count_);
  total_serializer.WriteRawBytes(export_serializer_.buffer_,
                                 export_serializer_.buffer_size_);

  if (has_error()) {
    return;
  }

  auto result = total_serializer.Release();
  buffer = result.first;
  buffer_size = result.second;
}

bool WebSnapshotSerializer::InsertIntoIndexMap(ObjectCacheIndexMap& map,
                                               Handle<HeapObject> object,
                                               uint32_t& id) {
  if (static_cast<uint32_t>(map.size()) >=
      std::numeric_limits<uint32_t>::max()) {
    Throw("Web snapshot: Too many objects");
    return true;
  }
  int index_out;
  bool found = map.LookupOrInsert(object, &index_out);
  id = static_cast<uint32_t>(index_out);
  return found;
}

// Format:
// - Length
// - Raw bytes (data)
void WebSnapshotSerializer::SerializeString(Handle<String> string,
                                            uint32_t& id) {
  if (InsertIntoIndexMap(string_ids_, string, id)) {
    return;
  }

  // TODO(v8:11525): Always write strings as UTF-8.
  string = String::Flatten(isolate_, string);
  DisallowGarbageCollection no_gc;
  String::FlatContent flat = string->GetFlatContent(no_gc);
  DCHECK(flat.IsFlat());
  if (flat.IsOneByte()) {
    Vector<const uint8_t> chars = flat.ToOneByteVector();
    string_serializer_.WriteUint32(chars.length());
    string_serializer_.WriteRawBytes(chars.begin(),
                                     chars.length() * sizeof(uint8_t));
  } else if (flat.IsTwoByte()) {
    // TODO(v8:11525): Support two-byte strings.
    UNREACHABLE();
  } else {
    UNREACHABLE();
  }
}

// Format (serialized shape):
// - Property count
// - For each property
//   - String id (name)
void WebSnapshotSerializer::SerializeMap(Handle<Map> map, uint32_t& id) {
  if (InsertIntoIndexMap(map_ids_, map, id)) {
    return;
  }

  std::vector<uint32_t> string_ids;
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    Handle<Name> key(map->instance_descriptors(kRelaxedLoad).GetKey(i),
                     isolate_);
    if (!key->IsString()) {
      Throw("Web snapshot: Key is not a string");
      return;
    }

    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    if (details.IsDontEnum()) {
      Throw("Web snapshot: Non-enumerable properties not supported");
      return;
    }

    if (details.location() != kField) {
      Throw("Web snapshot: Properties which are not fields not supported");
      return;
    }

    uint32_t string_id = 0;
    SerializeString(Handle<String>::cast(key), string_id);
    string_ids.push_back(string_id);

    // TODO(v8:11525): Support property attributes.
  }
  map_serializer_.WriteUint32(static_cast<uint32_t>(string_ids.size()));
  for (auto i : string_ids) {
    map_serializer_.WriteUint32(i);
  }
}

// Format (serialized function):
// - 0 if there's no context, 1 + context id otherwise
// - String id (source string)
void WebSnapshotSerializer::SerializeJSFunction(Handle<JSFunction> function,
                                                uint32_t& id) {
  if (InsertIntoIndexMap(function_ids_, function, id)) {
    return;
  }

  if (!function->shared().HasSourceCode()) {
    Throw("Web snapshot: Function without source code");
    return;
  }

  Handle<Context> context(function->context(), isolate_);
  if (context->IsNativeContext()) {
    function_serializer_.WriteUint32(0);
  } else {
    DCHECK(context->IsFunctionContext());
    uint32_t context_id = 0;
    SerializeContext(context, context_id);
    function_serializer_.WriteUint32(context_id + 1);
  }

  // TODO(v8:11525): For inner functions, create a "substring" type, so that we
  // don't need to serialize the same content twice.
  Handle<String> full_source(
      String::cast(Script::cast(function->shared().script()).source()),
      isolate_);
  int start = function->shared().StartPosition();
  int end = function->shared().EndPosition();
  Handle<String> source =
      isolate_->factory()->NewSubString(full_source, start, end);
  uint32_t source_id = 0;
  SerializeString(source, source_id);
  function_serializer_.WriteUint32(source_id);

  printf("function source index is %u\n", source_id);

  // TODO(v8:11525): Serialize .prototype.
  // TODO(v8:11525): Support properties in functions.
}

// Format (serialized context):
// - 0 if there's no parent context, 1 + parent context id otherwise
// - Variable count
// - For each variable:
//   - String id (name)
//   - Serialized value
void WebSnapshotSerializer::SerializeContext(Handle<Context> context,
                                             uint32_t& id) {
  // Make sure the parent context is serialized first.
  uint32_t parent_context_id = 0;
  if (!context->previous().IsNativeContext()) {
    SerializeContext(handle(context->previous(), isolate_), parent_context_id);
    ++parent_context_id;
  }

  if (InsertIntoIndexMap(context_ids_, context, id)) {
    return;
  }

  context_serializer_.WriteUint32(parent_context_id);

  Handle<ScopeInfo> scope_info(context->scope_info(), isolate_);
  int count = scope_info->ContextLocalCount();
  context_serializer_.WriteUint32(count);

  for (int i = 0; i < count; ++i) {
    // TODO(v8:11525): support parameters
    // TODO(v8:11525): distinguish variable modes?
    Handle<String> name(scope_info->context_local_names(i), isolate_);
    uint32_t string_id = 0;
    SerializeString(name, string_id);
    context_serializer_.WriteUint32(string_id);
    Handle<Object> value(context->get(scope_info->ContextHeaderLength() + i),
                         isolate_);
    WriteValue(value, context_serializer_);
  }
}

void WebSnapshotSerializer::SerializeJSObject(Handle<JSObject> object,
                                              uint32_t& id) {
  DCHECK(!object->IsJSFunction());
  if (InsertIntoIndexMap(object_ids_, object, id)) {
    return;
  }
  pending_objects_.push(object);
}

// Format (serialized object):
// - Shape id
// - For each property:
//   - Serialized value
void WebSnapshotSerializer::SerializePendingJSObject(Handle<JSObject> object) {
  Handle<Map> map(object->map(), isolate_);
  uint32_t map_id = 0;
  SerializeMap(map, map_id);

  if (*map != object->map()) {
    Throw("Web snapshot: Map changed");
    return;
  }

  object_serializer_.WriteUint32(map_id);

  for (InternalIndex i : map->IterateOwnDescriptors()) {
    PropertyDetails details =
        map->instance_descriptors(kRelaxedLoad).GetDetails(i);
    FieldIndex field_index = FieldIndex::ForDescriptor(*map, i);
    Handle<Object> value =
        JSObject::FastPropertyAt(object, details.representation(), field_index);
    WriteValue(value, object_serializer_);
  }
}

// Format (serialized export):
// - String id (export name)
// - Object id (exported object)
void WebSnapshotSerializer::SerializeExport(Handle<JSObject> object,
                                            const std::string& export_name) {
  // TODO(v8:11525): Support exporting functions.
  ++export_count_;
  Handle<String> export_name_string =
      isolate_->factory()
          ->NewStringFromOneByte(Vector<const uint8_t>(
              reinterpret_cast<const uint8_t*>(export_name.c_str()),
              static_cast<int>(export_name.length())))
          .ToHandleChecked();
  uint32_t string_id = 0;
  SerializeString(export_name_string, string_id);
  uint32_t object_id = 0;
  SerializeJSObject(object, object_id);
  export_serializer_.WriteUint32(string_id);
  export_serializer_.WriteUint32(object_id);
}

// Format (serialized value):
// - Type id (ValueType enum)
// - Value or id (interpretation depends on the type)
void WebSnapshotSerializer::WriteValue(Handle<Object> object,
                                       ValueSerializer& serializer) {
  uint32_t id = 0;
  if (object->IsSmi()) {
    // TODO(v8:11525): Implement.
    UNREACHABLE();
  }

  DCHECK(object->IsHeapObject());
  switch (HeapObject::cast(*object).map().instance_type()) {
    case ODDBALL_TYPE:
      // TODO(v8:11525): Implement.
      UNREACHABLE();
    case HEAP_NUMBER_TYPE:
      // TODO(v8:11525): Implement.
      UNREACHABLE();
    case JS_FUNCTION_TYPE:
      SerializeJSFunction(Handle<JSFunction>::cast(object), id);
      serializer.WriteUint32(ValueType::FUNCTION_ID);
      serializer.WriteUint32(id);
      break;
    case JS_OBJECT_TYPE:
      SerializeJSObject(Handle<JSObject>::cast(object), id);
      serializer.WriteUint32(ValueType::OBJECT_ID);
      serializer.WriteUint32(id);
      break;
    default:
      if (object->IsString()) {
        SerializeString(Handle<String>::cast(object), id);
        serializer.WriteUint32(ValueType::STRING_ID);
        serializer.WriteUint32(id);
      } else {
        Throw("Web snapshot: Unsupported object");
      }
  }
  // TODO(v8:11525): Support more types.
}

WebSnapshotDeserializer::WebSnapshotDeserializer(v8::Isolate* isolate)
    : WebSnapshotSerializerDeserializer(
          reinterpret_cast<v8::internal::Isolate*>(isolate)) {}

bool WebSnapshotDeserializer::UseWebSnapshot(const uint8_t* data,
                                             size_t buffer_size) {
  if (strings_.size() > 0) {
    Throw("Web snapshot: Can't reuse WebSnapshotDeserializer");
    return false;
  }

  base::ElapsedTimer timer;
  if (FLAG_trace_web_snapshot) {
    timer.Start();
  }

  HandleScope scope(isolate_);
  size_t ix = 0;
  DeserializeStrings(data, ix, buffer_size);
  DeserializeMaps(data, ix, buffer_size);
  DeserializeContexts(data, ix, buffer_size);
  DeserializeFunctions(data, ix, buffer_size);
  DeserializeObjects(data, ix, buffer_size);
  DeserializeExports(data, ix, buffer_size);
  if (ix != buffer_size) {
    Throw("Web snapshot: Snapshot length mismatch");
    return false;
  }

  if (FLAG_trace_web_snapshot) {
    double ms = timer.Elapsed().InMillisecondsF();
    PrintF("[Deserializing snapshot (%zu bytes) took %0.3f ms]\n", buffer_size,
           ms);
  }

  // TODO(v8:11525): Add verification mode; verify the objects we just produced.
  return !has_error();
}

void WebSnapshotDeserializer::DeserializeStrings(const uint8_t* data,
                                                 size_t& ix, size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("Web snapshot: Malformed string table");
    return;
  }
  for (uint32_t i = 0; i < count; ++i) {
    // TODO(v8:11525): Read strings as UTF-8.
    MaybeHandle<String> maybe_string = deserializer.ReadOneByteString();
    Handle<String> string;
    if (!maybe_string.ToHandle(&string)) {
      Throw("Web snapshot: Malformed string");
      return;
    }
    strings_.emplace_back(string);
  }
  ix = deserializer.position_ - data;
}

void WebSnapshotDeserializer::DeserializeMaps(const uint8_t* data, size_t& ix,
                                              size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t map_count;
  if (!deserializer.ReadUint32(&map_count)) {
    Throw("Web snapshot: Malformed shape table");
    return;
  }
  for (uint32_t i = 0; i < map_count; ++i) {
    uint32_t property_count;
    if (!deserializer.ReadUint32(&property_count)) {
      Throw("Web snapshot: Malformed shape");
      return;
    }
    if (property_count > kMaxNumberOfDescriptors) {
      Throw("Web snapshot: Malformed shape: too many properties");
      return;
    }

    Handle<DescriptorArray> descriptors =
        isolate_->factory()->NewDescriptorArray(0, property_count);
    for (uint32_t p = 0; p < property_count; ++p) {
      uint32_t string_id;
      if (!deserializer.ReadUint32(&string_id) ||
          string_id >= strings_.size()) {
        Throw("Web snapshot: Malformed shape");
        return;
      }
      Handle<String> key = strings_[string_id];
      if (!key->IsInternalizedString()) {
        key = isolate_->factory()->InternalizeString(key);
        strings_[string_id] = key;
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
}

void WebSnapshotDeserializer::DeserializeContexts(const uint8_t* data,
                                                  size_t& ix, size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("Web snapshot: Malformed context table");
    return;
  }
  printf("ctxt count %u\n", count);
  for (uint32_t i = 0; i < count; ++i) {
    printf("saw ctxt\n");
    uint32_t parent_context_id;
    // Parent context is serialized before child context. Note: not >= on purpose, we're going to subtract 1 later.
    if (!deserializer.ReadUint32(&parent_context_id) ||
        parent_context_id > contexts_.size()) {
      printf("parent ix %u\n", parent_context_id);
      Throw("Web snapshot: Malformed context");
      return;
    }
    printf("parent ix %u\n", parent_context_id);
    Handle<Context> parent;
    if (parent_context_id > 0) {
      parent = contexts_[parent_context_id - 1];
    } else {
      parent = handle(isolate_->context(), isolate_);
    }

    uint32_t variable_count;
    if (!deserializer.ReadUint32(&variable_count)) {
      Throw("Web snapshot: Malformed context");
      return;
    }
    printf("var count %u\n", variable_count);
    const int length = ScopeInfo::kVariablePartIndex + 2 * variable_count;
    // TODO(v8:11525): Enforce upper limit for variable count.
    Handle<ScopeInfo> scope_info = isolate_->factory()->NewScopeInfo(length);
    // TODO(v8:11525): Decide how to handle language modes. (The code below sets the language mode as strict.)
    // TODO(v8:11525): Support context-allocating receiver.
    int flags =
        ScopeInfo::ScopeTypeBits::encode(ScopeType::FUNCTION_SCOPE) |
        ScopeInfo::SloppyEvalCanExtendVarsBit::encode(false) |
        ScopeInfo::LanguageModeBit::encode(LanguageMode::kStrict) |
        ScopeInfo::DeclarationScopeBit::encode(true) |
        ScopeInfo::ReceiverVariableBits::encode(VariableAllocationInfo::STACK) |
        ScopeInfo::HasClassBrandBit::encode(false) |
        ScopeInfo::HasSavedClassVariableIndexBit::encode(false) |
        ScopeInfo::HasNewTargetBit::encode(false) |
        ScopeInfo::FunctionVariableBits::encode(VariableAllocationInfo::STACK) |
        ScopeInfo::HasInferredFunctionNameBit::encode(false) |
        ScopeInfo::IsAsmModuleBit::encode(false) |
        ScopeInfo::HasSimpleParametersBit::encode(true) |
        ScopeInfo::FunctionKindBits::encode(FunctionKind::kNormalFunction) |
        ScopeInfo::HasOuterScopeInfoBit::encode(false) |
        ScopeInfo::IsDebugEvaluateScopeBit::encode(false) |
        ScopeInfo::ForceContextAllocationBit::encode(false) |
        ScopeInfo::PrivateNameLookupSkipsOuterClassBit::encode(false) |
        ScopeInfo::HasContextExtensionSlotBit::encode(false) |
        ScopeInfo::IsReplModeScopeBit::encode(false) |
        ScopeInfo::HasLocalsBlockListBit::encode(false);
    scope_info->set_flags(flags);

    scope_info->set_context_local_count(variable_count);
    // TODO(v8:11525): Support parameters.
    scope_info->set_parameter_count(0);
    Handle<Context> context =
        isolate_->factory()->NewFunctionContext(parent, scope_info);
    contexts_.emplace_back(context);

    const int context_local_base = ScopeInfo::kVariablePartIndex;
    const int context_local_info_base = context_local_base + variable_count;
    for (int variable_index = 0; variable_index < static_cast<int>(variable_count);
         ++variable_index) {
      uint32_t string_id;
      if (!deserializer.ReadUint32(&string_id) ||
          string_id >= strings_.size()) {
        Throw("Web snapshot: Malformed context");
        return;
      }
      Handle<String> name = strings_[string_id];
      printf("name\n");
      name->Print();
      scope_info->set(context_local_base + variable_index, *name);

      // TODO(v8:11525): Support variable modes etc.
      uint32_t info =
          ScopeInfo::VariableModeBits::encode(VariableMode::kLet) |
          ScopeInfo::InitFlagBit::encode(InitializationFlag::kNeedsInitialization) |
          ScopeInfo::MaybeAssignedFlagBit::encode(MaybeAssignedFlag::kMaybeAssigned) |
          ScopeInfo::ParameterNumberBits::encode(ScopeInfo::ParameterNumberBits::kMax) |
          ScopeInfo::IsStaticFlagBit::encode(IsStaticFlag::kNotStatic);
      scope_info->set(context_local_info_base + variable_index, Smi::FromInt(info));

      Handle<Object> value;
      uint32_t value_type;
      if (!deserializer.ReadUint32(&value_type)) {
        Throw("Web snapshot: Malformed context variable");
        return;
      }
      switch (value_type) {
        case ValueType::STRING_ID: {
          printf("reading string value for variable\n");
          uint32_t string_id;
          if (!deserializer.ReadUint32(&string_id) ||
              string_id >= strings_.size()) {
            Throw("Web snapshot: Malformed context variable");
            return;
          }
          value = strings_[string_id];
          value->Print();
          break;
        }
        case ValueType::OBJECT_ID:
          // TODO(v8:11525): Handle objects.
          UNREACHABLE();
          break;
        case ValueType::FUNCTION_ID:
          // TODO(v8:11525): Handle functions.
          UNREACHABLE();
          break;
        default:
          // TODO(v8:11525): Handle other value types.
          Throw("Web snapshot: Unsupported value type");
          return;
      }
      context->set(scope_info->ContextHeaderLength() + variable_index, *value);
    }
  }
  printf("done reading context\n");
  ix = deserializer.position_ - data;
}

void WebSnapshotDeserializer::DeserializeFunctions(const uint8_t* data,
                                                   size_t& ix, size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("Web snapshot: Malformed function table");
    return;
  }
  printf("function count %u\n", count);
  for (uint32_t i = 0; i < count; ++i) {
    uint32_t context_id;
    // Note: > (not >= on purpose, we will subtract 1).
    if (!deserializer.ReadUint32(&context_id) ||
        context_id > contexts_.size()) {
      Throw("Web snapshot: Malformed function");
      return;
    }
    printf("context index %u\n", context_id);
    uint32_t source_id;
    if (!deserializer.ReadUint32(&source_id) ||
        source_id >= strings_.size()) {
      Throw("Web snapshot: Malformed function");
      return;
    }
    printf("source index %u\n", source_id);
    Handle<String> source = strings_[source_id];

    // See CreateDynamicFunction which builds the function in a similar way.
    /*IncrementalStringBuilder builder(isolate_);
    builder.AppendCString("function anonymous");
    builder.AppendString(source);
    //builder.AppendCString(")");
    MaybeHandle<String> maybe_source = builder.Finish();
    if (!maybe_source.ToHandle(&source)) {
      Throw("Web snapshot: Error when creating function");
      return;
    }
    source->Print();*/

    // TODO(v8:11525): Support other function kinds.
    // FIXME: also treat some as toplevel
    Handle<Script> script = isolate_->factory()->NewScript(source);
    Handle<SharedFunctionInfo> shared = isolate_->factory()->NewSharedFunctionInfo(isolate_->factory()->empty_string(), MaybeHandle<Code>(),
                            Builtins::kCompileLazy, FunctionKind::kNormalFunction);
    shared->set_function_literal_id(1);
    shared->set_language_mode(LanguageMode::kStrict);
    shared->set_uncompiled_data(
      *isolate_->factory()->NewUncompiledDataWithoutPreparseData(
          ReadOnlyRoots(isolate_).empty_string_handle(), 0, source->length()));
    shared->set_script(*script);
    Handle<WeakFixedArray> infos(isolate_->factory()->NewWeakFixedArray(3, AllocationType::kOld));
    infos->Set(1, HeapObjectReference::Weak(*shared));
    script->set_shared_function_infos(*infos);


  /*UnoptimizedCompileState compile_state(isolate_);
      UnoptimizedCompileFlags flags =
          UnoptimizedCompileFlags::ForScriptCompile(isolate_, *script);
    ParseInfo info(isolate_, flags, &compile_state);
    //info.set_is_toplevel(false);
    ParseFunction(&info, shared, isolate_, parsing::ReportStatisticsMode::kNo);
*/
/*
    Handle<JSFunction> function_from_string;
    if (!Compiler::GetFunctionFromString(
             handle(isolate_->context().native_context(), isolate_), source,
             ONLY_SINGLE_FUNCTION_LITERAL, kNoSourcePosition, false)
             .ToHandle(&function_from_string)) {
      Throw("Web snapshot: Invalid function source code");
      return;
    }
    Handle<Object> result;
    if (!Execution::Call(isolate_, function_from_string,
                         isolate_->factory()->undefined_value(), 0, nullptr)
             .ToHandle(&result)) {
      Throw("Web snapshot: Error when creating function");
      return;
    }
    Handle<JSFunction> function = Handle<JSFunction>::cast(result);
    */
  //shared->set_function_literal_id(1);
   shared->Print();
   Handle<JSFunction> function = Factory::JSFunctionBuilder(isolate_, shared, isolate_->native_context()).Build();
    if (context_id > 0) {
      DCHECK_LT(context_id - 1, contexts_.size());
      Handle<Context> context = contexts_[context_id - 1];
      //context->Print();
      // Maybe we need to create a ScopeInfo?
      // FIXME: set outer scope info of shared
      function->set_context(*context);
      shared->set_outer_scope_info(context->scope_info());
    }
    functions_.emplace_back(function);
  }
  ix = deserializer.position_ - data;
  // FIXME: make sure references to global variables work too! Currently they don't.
}

void WebSnapshotDeserializer::DeserializeObjects(const uint8_t* data,
                                                 size_t& ix, size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t object_count;
  if (!deserializer.ReadUint32(&object_count)) {
    Throw("Web snapshot: Malformed objects table");
    return;
  }
  for (size_t i = 0; i < object_count; ++i) {
    uint32_t map_id;
    if (!deserializer.ReadUint32(&map_id) || map_id >= maps_.size()) {
      Throw("Web snapshot: Malformed object");
      return;
    }
    Handle<Map> map = maps_[map_id];
    DescriptorArray descriptors = map->instance_descriptors(kRelaxedLoad);
    int no_properties = map->NumberOfOwnDescriptors();
    Handle<PropertyArray> property_array =
        isolate_->factory()->NewPropertyArray(no_properties);
    for (int i = 0; i < no_properties; ++i) {
      Handle<Object> value;
      uint32_t value_type;
      if (!deserializer.ReadUint32(&value_type)) {
        Throw("Web snapshot: Malformed object property");
        return;
      }
      Representation wanted_representation;
      switch (value_type) {
        case ValueType::STRING_ID: {
          uint32_t string_id;
          if (!deserializer.ReadUint32(&string_id) ||
              string_id >= strings_.size()) {
            Throw("Web snapshot: Malformed object property");
            return;
          }
          value = strings_[string_id];
          wanted_representation = Representation::Tagged();
          break;
        }
        case ValueType::OBJECT_ID:
          // TODO(v8:11525): Handle circular references.
          UNREACHABLE();
          break;
        case ValueType::FUNCTION_ID: {
          // Functions have been deserialized already.
          uint32_t function_id;
          if (!deserializer.ReadUint32(&function_id) ||
              function_id >= functions_.size()) {
            Throw("Web snapshot: Malformed object property");
            return;
          }
          value = functions_[function_id];
          wanted_representation = Representation::Tagged();
          break;
        }
        default:
          Throw("Web snapshot: Unsupported value type");
          return;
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
        // TODO(v8:11525): Support this case too.
        UNREACHABLE();
      }

      property_array->set(i, *value);
    }
    Handle<JSObject> object = isolate_->factory()->NewJSObjectFromMap(map);
    object->set_raw_properties_or_hash(*property_array);
    objects_.emplace_back(object);
  }
  ix = deserializer.position_ - data;
}

void WebSnapshotDeserializer::DeserializeExports(const uint8_t* data,
                                                 size_t& ix, size_t size) {
  ValueDeserializer deserializer(isolate_, &data[ix], size - ix);
  uint32_t count;
  if (!deserializer.ReadUint32(&count)) {
    Throw("Web snapshot: Malformed export table");
    return;
  }
  for (uint32_t i = 0; i < count; ++i) {
    uint32_t string_id = 0, object_id = 0;
    if (!deserializer.ReadUint32(&string_id) || string_id >= strings_.size() ||
        !deserializer.ReadUint32(&object_id) || object_id >= objects_.size()) {
      Throw("Web snapshot: Malformed export");
      return;
    }
    Handle<String> export_name = strings_[string_id];
    Handle<Object> exported_object = objects_[object_id];

    auto result = Object::SetProperty(isolate_, isolate_->global_object(),
                                      export_name, exported_object);
    if (result.is_null()) {
      Throw("Web snapshot: Setting global property failed");
      return;
    }
  }
  ix = deserializer.position_ - data;
}

}  // namespace internal
}  // namespace v8
