// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/feedback-vector.h"

#include "src/base/optional.h"
#include "src/codegen/compiler.h"
#include "src/common/globals.h"
#include "src/deoptimizer/deoptimizer.h"
#include "src/diagnostics/code-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/local-factory-inl.h"
#include "src/ic/handler-configuration-inl.h"
#include "src/ic/ic-inl.h"
#include "src/objects/data-handler-inl.h"
#include "src/objects/feedback-vector-inl.h"
#include "src/objects/hash-table-inl.h"
#include "src/objects/map-inl.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

FeedbackSlot FeedbackVectorSpec::AddSlot(FeedbackSlotKind kind) {
  int slot = slot_count();
  int entries_per_slot = FeedbackMetadata::GetSlotSize(kind);
  append(kind);
  for (int i = 1; i < entries_per_slot; i++) {
    append(FeedbackSlotKind::kInvalid);
  }
  return FeedbackSlot(slot);
}

static bool IsPropertyNameFeedback(MaybeObject feedback) {
  Tagged<HeapObject> heap_object;
  if (!feedback.GetHeapObjectIfStrong(&heap_object)) return false;
  if (IsString(heap_object)) {
    DCHECK(IsInternalizedString(heap_object));
    return true;
  }
  if (!IsSymbol(heap_object)) return false;
  Tagged<Symbol> symbol = Symbol::cast(heap_object);
  ReadOnlyRoots roots = symbol->GetReadOnlyRoots();
  return symbol != roots.uninitialized_symbol() &&
         symbol != roots.mega_dom_symbol() &&
         symbol != roots.megamorphic_symbol();
}

std::ostream& operator<<(std::ostream& os, FeedbackSlotKind kind) {
  return os << FeedbackMetadata::Kind2String(kind);
}

FeedbackSlotKind FeedbackMetadata::GetKind(FeedbackSlot slot) const {
  int index = VectorICComputer::index(0, slot.ToInt());
  int data = get(index);
  return VectorICComputer::decode(data, slot.ToInt());
}

void FeedbackMetadata::SetKind(FeedbackSlot slot, FeedbackSlotKind kind) {
  int index = VectorICComputer::index(0, slot.ToInt());
  int data = get(index);
  int new_data = VectorICComputer::encode(data, slot.ToInt(), kind);
  set(index, new_data);
}

// static
template <typename IsolateT>
Handle<FeedbackMetadata> FeedbackMetadata::New(IsolateT* isolate,
                                               const FeedbackVectorSpec* spec) {
  auto* factory = isolate->factory();

  const int slot_count = spec == nullptr ? 0 : spec->slot_count();
  const int create_closure_slot_count =
      spec == nullptr ? 0 : spec->create_closure_slot_count();
  if (slot_count == 0 && create_closure_slot_count == 0) {
    return factory->empty_feedback_metadata();
  }
#ifdef DEBUG
  for (int i = 0; i < slot_count;) {
    DCHECK(spec);
    FeedbackSlotKind kind = spec->GetKind(FeedbackSlot(i));
    int entry_size = FeedbackMetadata::GetSlotSize(kind);
    for (int j = 1; j < entry_size; j++) {
      kind = spec->GetKind(FeedbackSlot(i + j));
      DCHECK_EQ(FeedbackSlotKind::kInvalid, kind);
    }
    i += entry_size;
  }
#endif

  Handle<FeedbackMetadata> metadata =
      factory->NewFeedbackMetadata(slot_count, create_closure_slot_count);

  // Initialize the slots. The raw data section has already been pre-zeroed in
  // NewFeedbackMetadata.
  for (int i = 0; i < slot_count; i++) {
    DCHECK(spec);
    FeedbackSlot slot(i);
    FeedbackSlotKind kind = spec->GetKind(slot);
    metadata->SetKind(slot, kind);
  }

  return metadata;
}

template Handle<FeedbackMetadata> FeedbackMetadata::New(
    Isolate* isolate, const FeedbackVectorSpec* spec);
template Handle<FeedbackMetadata> FeedbackMetadata::New(
    LocalIsolate* isolate, const FeedbackVectorSpec* spec);

bool FeedbackMetadata::SpecDiffersFrom(
    const FeedbackVectorSpec* other_spec) const {
  if (other_spec->slot_count() != slot_count()) {
    return true;
  }

  int slots = slot_count();
  for (int i = 0; i < slots;) {
    FeedbackSlot slot(i);
    FeedbackSlotKind kind = GetKind(slot);
    int entry_size = FeedbackMetadata::GetSlotSize(kind);

    if (kind != other_spec->GetKind(slot)) {
      return true;
    }
    i += entry_size;
  }
  return false;
}

const char* FeedbackMetadata::Kind2String(FeedbackSlotKind kind) {
  switch (kind) {
    case FeedbackSlotKind::kInvalid:
      return "Invalid";
    case FeedbackSlotKind::kCall:
      return "Call";
    case FeedbackSlotKind::kLoadProperty:
      return "LoadProperty";
    case FeedbackSlotKind::kLoadGlobalInsideTypeof:
      return "LoadGlobalInsideTypeof";
    case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
      return "LoadGlobalNotInsideTypeof";
    case FeedbackSlotKind::kLoadKeyed:
      return "LoadKeyed";
    case FeedbackSlotKind::kHasKeyed:
      return "HasKeyed";
    case FeedbackSlotKind::kSetNamedSloppy:
      return "SetNamedSloppy";
    case FeedbackSlotKind::kSetNamedStrict:
      return "SetNamedStrict";
    case FeedbackSlotKind::kDefineNamedOwn:
      return "DefineNamedOwn";
    case FeedbackSlotKind::kDefineKeyedOwn:
      return "DefineKeyedOwn";
    case FeedbackSlotKind::kStoreGlobalSloppy:
      return "StoreGlobalSloppy";
    case FeedbackSlotKind::kStoreGlobalStrict:
      return "StoreGlobalStrict";
    case FeedbackSlotKind::kSetKeyedSloppy:
      return "StoreKeyedSloppy";
    case FeedbackSlotKind::kSetKeyedStrict:
      return "StoreKeyedStrict";
    case FeedbackSlotKind::kStoreInArrayLiteral:
      return "StoreInArrayLiteral";
    case FeedbackSlotKind::kBinaryOp:
      return "BinaryOp";
    case FeedbackSlotKind::kCompareOp:
      return "CompareOp";
    case FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral:
      return "DefineKeyedOwnPropertyInLiteral";
    case FeedbackSlotKind::kLiteral:
      return "Literal";
    case FeedbackSlotKind::kForIn:
      return "ForIn";
    case FeedbackSlotKind::kInstanceOf:
      return "InstanceOf";
    case FeedbackSlotKind::kCloneObject:
      return "CloneObject";
    case FeedbackSlotKind::kJumpLoop:
      return "JumpLoop";
  }
}

FeedbackSlotKind FeedbackVector::GetKind(FeedbackSlot slot) const {
  DCHECK(!is_empty());
  return metadata()->GetKind(slot);
}

FeedbackSlotKind FeedbackVector::GetKind(FeedbackSlot slot,
                                         AcquireLoadTag tag) const {
  DCHECK(!is_empty());
  return metadata(tag)->GetKind(slot);
}

// static
Handle<ClosureFeedbackCellArray> ClosureFeedbackCellArray::New(
    Isolate* isolate, Handle<SharedFunctionInfo> shared,
    AllocationType allocation) {
  int length = shared->feedback_metadata()->create_closure_slot_count();
  if (length == 0) {
    return isolate->factory()->empty_closure_feedback_cell_array();
  }

  // Pre-allocate the cells s.t. we can initialize `result` without further
  // allocation.
  Handle<HeapObject> undefined = isolate->factory()->undefined_value();
  std::vector<Handle<FeedbackCell>> cells;
  cells.reserve(length);
  for (int i = 0; i < length; i++) {
    cells.push_back(isolate->factory()->NewNoClosuresCell(undefined));
  }

  base::Optional<DisallowGarbageCollection> no_gc;
  auto result = Allocate(isolate, length, &no_gc, allocation);
  for (int i = 0; i < length; i++) {
    result->set(i, *cells[i]);
  }

  return result;
}

// static
Handle<FeedbackVector> FeedbackVector::New(
    Isolate* isolate, Handle<SharedFunctionInfo> shared,
    Handle<ClosureFeedbackCellArray> closure_feedback_cell_array,
    Handle<FeedbackCell> parent_feedback_cell,
    IsCompiledScope* is_compiled_scope) {
  DCHECK(is_compiled_scope->is_compiled());
  Factory* factory = isolate->factory();

  Handle<FeedbackMetadata> feedback_metadata(shared->feedback_metadata(),
                                             isolate);
  const int slot_count = feedback_metadata->slot_count();

  Handle<FeedbackVector> vector = factory->NewFeedbackVector(
      shared, closure_feedback_cell_array, parent_feedback_cell);

  DCHECK_EQ(vector->length(), slot_count);

  DCHECK_EQ(vector->shared_function_info(), *shared);
  DCHECK_EQ(vector->tiering_state(), TieringState::kNone);
  DCHECK(!vector->maybe_has_maglev_code());
  DCHECK(!vector->maybe_has_turbofan_code());
  DCHECK_EQ(vector->invocation_count(), 0);
  DCHECK(vector->maybe_optimized_code()->IsCleared());

  // Ensure we can skip the write barrier
  Handle<Symbol> uninitialized_sentinel = UninitializedSentinel(isolate);
  DCHECK_EQ(ReadOnlyRoots(isolate).uninitialized_symbol(),
            *uninitialized_sentinel);
  for (int i = 0; i < slot_count;) {
    FeedbackSlot slot(i);
    FeedbackSlotKind kind = feedback_metadata->GetKind(slot);
    int entry_size = FeedbackMetadata::GetSlotSize(kind);

    MaybeObject extra_value = MaybeObject::FromObject(*uninitialized_sentinel);
    switch (kind) {
      case FeedbackSlotKind::kLoadGlobalInsideTypeof:
      case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
      case FeedbackSlotKind::kStoreGlobalSloppy:
      case FeedbackSlotKind::kStoreGlobalStrict:
      case FeedbackSlotKind::kJumpLoop:
        vector->Set(slot, HeapObjectReference::ClearedValue(isolate),
                    SKIP_WRITE_BARRIER);
        break;
      case FeedbackSlotKind::kForIn:
      case FeedbackSlotKind::kCompareOp:
      case FeedbackSlotKind::kBinaryOp:
        vector->Set(slot, Smi::zero(), SKIP_WRITE_BARRIER);
        break;
      case FeedbackSlotKind::kLiteral:
        vector->Set(slot, Smi::zero(), SKIP_WRITE_BARRIER);
        break;
      case FeedbackSlotKind::kCall:
        vector->Set(slot, *uninitialized_sentinel, SKIP_WRITE_BARRIER);
        extra_value = MaybeObject::FromObject(Smi::zero());
        break;
      case FeedbackSlotKind::kCloneObject:
      case FeedbackSlotKind::kLoadProperty:
      case FeedbackSlotKind::kLoadKeyed:
      case FeedbackSlotKind::kHasKeyed:
      case FeedbackSlotKind::kSetNamedSloppy:
      case FeedbackSlotKind::kSetNamedStrict:
      case FeedbackSlotKind::kDefineNamedOwn:
      case FeedbackSlotKind::kDefineKeyedOwn:
      case FeedbackSlotKind::kSetKeyedSloppy:
      case FeedbackSlotKind::kSetKeyedStrict:
      case FeedbackSlotKind::kStoreInArrayLiteral:
      case FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral:
      case FeedbackSlotKind::kInstanceOf:
        vector->Set(slot, *uninitialized_sentinel, SKIP_WRITE_BARRIER);
        break;

      case FeedbackSlotKind::kInvalid:
        UNREACHABLE();
    }
    for (int j = 1; j < entry_size; j++) {
      vector->Set(slot.WithOffset(j), extra_value, SKIP_WRITE_BARRIER);
    }
    i += entry_size;
  }

  if (!isolate->is_best_effort_code_coverage()) {
    AddToVectorsForProfilingTools(isolate, vector);
  }
  parent_feedback_cell->set_value(*vector, kReleaseStore);
  return vector;
}

// static
Handle<FeedbackVector> FeedbackVector::NewForTesting(
    Isolate* isolate, const FeedbackVectorSpec* spec) {
  Handle<FeedbackMetadata> metadata = FeedbackMetadata::New(isolate, spec);
  Handle<SharedFunctionInfo> shared =
      isolate->factory()->NewSharedFunctionInfoForBuiltin(
          isolate->factory()->empty_string(), Builtin::kIllegal);
  // Set the raw feedback metadata to circumvent checks that we are not
  // overwriting existing metadata.
  shared->set_raw_outer_scope_info_or_feedback_metadata(*metadata);
  Handle<ClosureFeedbackCellArray> closure_feedback_cell_array =
      ClosureFeedbackCellArray::New(isolate, shared);
  Handle<FeedbackCell> parent_cell = isolate->factory()->NewNoClosuresCell(
      isolate->factory()->undefined_value());

  IsCompiledScope is_compiled_scope(shared->is_compiled_scope(isolate));
  return FeedbackVector::New(isolate, shared, closure_feedback_cell_array,
                             parent_cell, &is_compiled_scope);
}

// static
Handle<FeedbackVector> FeedbackVector::NewWithOneBinarySlotForTesting(
    Zone* zone, Isolate* isolate) {
  FeedbackVectorSpec one_slot(zone);
  one_slot.AddBinaryOpICSlot();
  return NewForTesting(isolate, &one_slot);
}

// static
Handle<FeedbackVector> FeedbackVector::NewWithOneCompareSlotForTesting(
    Zone* zone, Isolate* isolate) {
  FeedbackVectorSpec one_slot(zone);
  one_slot.AddCompareICSlot();
  return NewForTesting(isolate, &one_slot);
}

// static
void FeedbackVector::AddToVectorsForProfilingTools(
    Isolate* isolate, Handle<FeedbackVector> vector) {
  DCHECK(!isolate->is_best_effort_code_coverage());
  if (!vector->shared_function_info()->IsSubjectToDebugging()) return;
  Handle<ArrayList> list = Handle<ArrayList>::cast(
      isolate->factory()->feedback_vectors_for_profiling_tools());
  list = ArrayList::Add(isolate, list, vector);
  isolate->SetFeedbackVectorsForProfilingTools(*list);
}

void Extend(uint32_t** buffer, int* buffer_index, int* buffer_length) {
  *buffer_length *= 2;
  uint32_t* tmp = new uint32_t[*buffer_length];
  memcpy(tmp, *buffer, (*buffer_index) * 4);
  delete[] (*buffer);
  *buffer = tmp;
}

void AppendInt(uint32_t** buffer, int* buffer_index, int* buffer_length,
               int data) {
  if (*buffer_index + 1 > *buffer_length)
    Extend(buffer, buffer_index, buffer_length);
  (*buffer)[(*buffer_index)++] = data;
}

void AppendString(uint32_t** buffer, int* buffer_index, int* buffer_length,
                  Tagged<String> str) {
  while (*buffer_index + str->length() / 4 + 2 > *buffer_length)
    Extend(buffer, buffer_index, buffer_length);
  AppendInt(buffer, buffer_index, buffer_length, str->length());
  uint8_t* buffer_ptr = reinterpret_cast<uint8_t*>((*buffer) + *buffer_index);
  DisallowGarbageCollection no_gc;
  CopyChars<uint8_t, uint8_t>(
      buffer_ptr, str->GetCharVector<uint8_t>(no_gc).begin(), str->length());
  *buffer_index += str->length() / 4 + 1;
  for (int i = 0, length = (str->length() % 4) ? (4 - str->length() % 4) : 4;
       i < length; i++) {
    buffer_ptr[str->length() + i] = '\0';
  }
}

bool SerializeMap(Isolate* isolate, uint32_t** buffer, int* buffer_index,
                  int* buffer_length, Tagged<Map> map,
                  Tagged<JSFunction> function,
                  base::SmallVector<Tagged<Map>, 8>& serialized_maps) {
  size_t serialized_maps_size = serialized_maps.size();
  for (size_t i = 0; i < serialized_maps_size; i++) {
    if (map == serialized_maps[i]) {
      AppendInt(buffer, buffer_index, buffer_length,
                1 << 31 | 0 << 24 | static_cast<int>(i));
      return true;
    }
  }
#if V8_STATIC_ROOTS_BOOL
  if (IsReadOnlyHeapObject(map)) {
    for (int i = 0, size = StaticReadOnlyRootsPointerTable.size(); i < size;
         i++) {
      if (Tagged<Object>(V8HeapCompressionScheme::DecompressTagged(
              isolate, StaticReadOnlyRootsPointerTable[i])) == map) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 10 << 24 | i);
        serialized_maps.push_back(map);
        return true;
      }
    }
    return false;
  }
#endif  // V8_STATIC_ROOTS_BOOL
  Handle<NativeContext> native_context = isolate->native_context();
  for (int i = 0, length = native_context->length(); i < length; i++) {
    if (IsMap(native_context->get(i)) && map == native_context->get(i)) {
      AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 1 << 24 | i);
      serialized_maps.push_back(map);
      return true;
    }
    if (IsHeapObject(native_context->get(i)) &&
        map == HeapObject::cast(native_context->get(i))->map()) {
      AppendInt(buffer, buffer_index, buffer_length,
                1 << 31 | 1 << 24 | 1 << 23 | i);
      serialized_maps.push_back(map);
      return true;
    }
    if (IsJSFunction(native_context->get(i)) &&
        JSFunction::cast(native_context->get(i))->has_prototype_slot() &&
        map == JSFunction::cast(native_context->get(i))->initial_map()) {
      AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 1 << 24 | i);
      serialized_maps.push_back(map);
      return true;
    }
  }
  if (map->instance_type() != InstanceType::JS_OBJECT_TYPE) return false;
  if (!IsJSFunction(map->GetConstructor())) return false;
  Tagged<JSFunction> constructor = JSFunction::cast(map->GetConstructor());
  bool constructor_is_native_context_function =
      map->GetConstructor() == native_context->object_function();
  if (constructor_is_native_context_function &&
      map->instance_descriptors()->number_of_entries() >
          map->NumberOfOwnDescriptors()) {
    return false;
  }
  bool constructor_is_global_function = false;
  Handle<JSGlobalObject> global(isolate->global_object());
  LookupIterator it(isolate, global,
                    Handle<Name>(constructor->shared()->Name(), isolate),
                    LookupIterator::OWN);
  if (it.IsFound()) {
    constructor_is_global_function = true;
  }
  int number_of_own_descriptors = map->NumberOfOwnDescriptors();
  int in_object_properties = map->GetInObjectProperties();
  AppendInt(
      buffer, buffer_index, buffer_length,
      1 << 31 |
          (constructor_is_native_context_function
               ? (in_object_properties > number_of_own_descriptors ? 3 : 8)
               : (constructor_is_global_function ? 4 : 6))
              << 24 |
          in_object_properties << 12 | number_of_own_descriptors);
  if (!constructor_is_native_context_function) {
    if (constructor_is_global_function) {
      Tagged<String> str = constructor->shared()->Name();
      if (!str->IsOneByteRepresentation()) return false;
      AppendString(buffer, buffer_index, buffer_length, str);
      AppendInt(buffer, buffer_index, buffer_length,
                constructor->shared()->StartPosition());
    } else {
      if (constructor == *function) {
        AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFF);
      } else {
        Tagged<Context> context = function->context();
        for (int i = 0; !IsNativeContext(context); i++) {
          int j = 2, length = context->length();
          for (; j < length; j++) {
            if (context->get(j) == constructor) {
              AppendInt(buffer, buffer_index, buffer_length, i << 24 | j << 12);
              break;
            }
            if (!IsJSObject(context->get(j))) continue;
            Tagged<JSObject> obj = JSObject::cast(context->get(j));
            if (obj->map()->instance_type() != JS_OBJECT_TYPE) continue;
            if (!obj->HasFastProperties()) continue;
            Tagged<DescriptorArray> descs = obj->map()->instance_descriptors();
            int k = 0, number_of_own_descriptors =
                           obj->map()->NumberOfOwnDescriptors();
            for (; k < number_of_own_descriptors; k++) {
              PropertyDetails details = descs->GetDetails(InternalIndex(k));
              if (details.location() != PropertyLocation::kField) continue;
              FieldIndex field_index =
                  FieldIndex::ForDetails(obj->map(), details);
              if (obj->RawFastPropertyAt(field_index) == constructor) {
                AppendInt(buffer, buffer_index, buffer_length,
                          1 << 28 | i << 24 | j << 12 | k);
                break;
              }
            }
            if (k < number_of_own_descriptors) break;
          }
          if (j < length) break;
          context = context->previous();
        }
        if (IsNativeContext(context)) {
          return false;
        }
      }
    }
  }
  Tagged<DescriptorArray> descs = map->instance_descriptors();
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    if (!IsString(descs->GetKey(i))) return false;
    Tagged<String> str = String::cast(descs->GetKey(i));
    if (!str->IsOneByteRepresentation()) return false;
    AppendString(buffer, buffer_index, buffer_length, str);
    // bit 28~31: Representation, bit 20~27: PropertyAttributes, bit 0:
    // constness
    PropertyDetails details = descs->GetDetails(i);
    if (details.location() != PropertyLocation::kField) return false;
    PropertyConstness constness = details.constness();
    Tagged<FieldType> field_type = descs->GetFieldType(i);
    if (IsClass(field_type)) {
      Tagged<Map> field_type_map = FieldType::AsClass(field_type);
      size_t j = 0;
      for (; j < serialized_maps_size; j++) {
        if (field_type_map == serialized_maps[j]) break;
      }
      if (j < serialized_maps_size) {
        AppendInt(buffer, buffer_index, buffer_length,
                  details.representation().kind() << 28 |
                      details.attributes() << 20 | static_cast<int>(j) << 12 |
                      (constness == PropertyConstness::kConst ? 1 : 0));
      } else {
        if (map == field_type_map) return false;
        AppendInt(buffer, buffer_index, buffer_length,
                  details.representation().kind() << 28 |
                      details.attributes() << 20 | 0xFE << 12 |
                      (constness == PropertyConstness::kConst ? 1 : 0));
        if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                          field_type_map, function, serialized_maps)) {
          return false;
        }
      }
    } else {
      AppendInt(buffer, buffer_index, buffer_length,
                details.representation().kind() << 28 |
                    details.attributes() << 20 | 0xFF << 12 |
                    (constness == PropertyConstness::kConst ? 1 : 0));
    }
  }
  serialized_maps.push_back(map);
  return true;
}

Tagged<JSFunction> DeserializeGlobalJSFunction(
    Isolate* isolate, Tagged<JSFunction> function,
    Tagged<FixedUInt32Array> data_array, int* data_index) {
  Handle<JSGlobalObject> global(isolate->global_object());
  int str_length = data_array->get((*data_index)++);
  int str_length_with_padding =
      str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
  char* str_char = new char[str_length_with_padding];
  for (int i = 0; i < str_length_with_padding / 4; i++) {
    *reinterpret_cast<uint32_t*>(str_char + i * 4) =
        data_array->get((*data_index)++);
  }
  Handle<String> func_name = isolate->factory()->InternalizeString(str_char);
  delete[] str_char;
  LookupIterator it(isolate, global, func_name, LookupIterator::OWN);
  if (!it.IsFound()) return JSFunction();
  int start_position = data_array->get((*data_index)++);
  for (; it.IsFound(); it.Next()) {
    Handle<Object> lookup_value = it.GetDataValue();
    if (IsJSFunction(*lookup_value)) {
      Tagged<JSFunction> lookup_function = JSFunction::cast(*lookup_value);
      if (lookup_function->shared()->StartPosition() == start_position) {
        return lookup_function;
      }
    }
  }
  return JSFunction();
}

Tagged<Map> DeserializeMap(
    Isolate* isolate, Tagged<JSFunction> function,
    Tagged<FixedUInt32Array> data_array, int* data_index,
    base::SmallVector<Tagged<Map>, 8>& deserialized_maps) {
  uint32_t tmp_data = data_array->get((*data_index)++);
  if (((tmp_data >> 24) & 0x7F) == 0) {
    if ((tmp_data & 0xFFFF) >= deserialized_maps.size()) return Map();
    Tagged<Map> map = deserialized_maps[tmp_data & 0xFFFFFF];
    return map;
  }
#if V8_STATIC_ROOTS_BOOL
  if (((tmp_data >> 24) & 0x7F) == 10) {
    Tagged<Map> map =
        Map::cast(Tagged<Object>(V8HeapCompressionScheme::DecompressTagged(
            isolate, StaticReadOnlyRootsPointerTable[tmp_data & 0xFFFFFF])));
    deserialized_maps.push_back(map);
    return map;
  }
#endif  // V8_STATIC_ROOTS_BOOL
  Handle<NativeContext> native_context = isolate->native_context();
  if (((tmp_data >> 24) & 0x7F) == 1) {
    int index = tmp_data & 0x7FFFFF;
    if (IsMap(native_context->get(index))) {
      Tagged<Map> map = Map::cast(native_context->get(index));
      deserialized_maps.push_back(map);
      return map;
    }
    Tagged<Map> map;
    if (tmp_data & 1 << 23) {
      map = HeapObject::cast(native_context->get(index))->map();
    } else {
      map = JSFunction::cast(native_context->get(index))->initial_map();
    }
    deserialized_maps.push_back(map);
    return map;
  }
  Handle<Map> transition_map;
  int number_of_own_descriptors = tmp_data & 0xFFF;
  if (((tmp_data >> 24) & 0x7F) == 6) {
    int context_index = data_array->get((*data_index)++);
    if (static_cast<uint32_t>(context_index) == 0xFFFFFFFF) {
      JSFunction::EnsureHasInitialMap(Handle<JSFunction>(function, isolate));
      transition_map = Handle<Map>(function->initial_map(), isolate);
    } else {
      int context_previous_index = (context_index >> 24) & 0xF,
          index_of_context = (context_index >> 12) & 0xFFF,
          index_of_object = context_index & 0xFFF;
      Tagged<Context> context = function->context();
      for (int i = 0; i < context_previous_index && context != *native_context;
           i++) {
        context = context->previous();
      }
      Tagged<Object> object = context->get(index_of_context);
      Tagged<JSFunction> constructor;
      if (context_index >> 28 == 0) {
        if (context == *native_context ||
            index_of_context >= context->length() || !IsJSFunction(object)) {
          return Map();
        }
        constructor = JSFunction::cast(context->get(index_of_context));
      } else if (context_index >> 28 == 1) {
        if (!IsJSObject(object)) return Map();
        Tagged<JSObject> obj = JSObject::cast(object);
        if (obj->map()->instance_type() != JS_OBJECT_TYPE) return Map();
        if (!obj->HasFastProperties()) return Map();
        Tagged<DescriptorArray> descs = obj->map()->instance_descriptors();
        InternalIndex index(index_of_object);
        PropertyDetails details = descs->GetDetails(index);
        if (details.location() != PropertyLocation::kField) return Map();
        FieldIndex field_index = FieldIndex::ForDetails(obj->map(), details);
        Tagged<Object> obj2 = obj->RawFastPropertyAt(field_index);
        if (!IsJSFunction(obj2)) return Map();
        constructor = JSFunction::cast(obj2);
      }
      JSFunction::EnsureHasInitialMap(Handle<JSFunction>(constructor, isolate));
      transition_map = Handle<Map>(constructor->initial_map(), isolate);
    }
  } else if (((tmp_data >> 24) & 0x7F) == 4) {
    Tagged<JSFunction> global_function =
        DeserializeGlobalJSFunction(isolate, function, data_array, data_index);
    if (!global_function.is_null()) return Map();
    JSFunction::EnsureHasInitialMap(
        Handle<JSFunction>(global_function, isolate));
    transition_map = Handle<Map>(global_function->initial_map(), isolate);
  } else if (((tmp_data >> 24) & 0x7F) == 3) {
    transition_map =
        Handle<Map>(native_context->object_function()->initial_map(), isolate);
  } else {
    transition_map = isolate->factory()->ObjectLiteralMapFromCache(
        native_context, number_of_own_descriptors);
  }
  for (int i = 0; i < number_of_own_descriptors; i++) {
    int str_length = data_array->get((*data_index)++);
    int str_length_with_padding =
        str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
    char* str_char = new char[str_length_with_padding];
    for (int j = 0; j < str_length_with_padding / 4; j++) {
      *reinterpret_cast<uint32_t*>(str_char + j * 4) =
          data_array->get((*data_index)++);
    }
    Handle<String> str = isolate->factory()->InternalizeString(str_char);
    delete[] str_char;
    uint32_t details = data_array->get((*data_index)++);
    PropertyAttributes attributes =
        static_cast<PropertyAttributes>((details >> 20) & 0xFF);
    // Todo: Do below thing only if below maybe_transition is null, else only
    // increase *data_index
    TransitionFlag flag = isolate->bootstrapper()->IsActive()
                              ? OMIT_TRANSITION
                              : INSERT_TRANSITION;
    Handle<FieldType> type;
    if (((details >> 12) & 0xFF) == 0xFF) {
      type = Handle<FieldType>(FieldType::Any(), isolate);
    } else if (((details >> 12) & 0xFF) == 0xFE) {
      Tagged<Map> field_type_map = DeserializeMap(
          isolate, function, data_array, data_index, deserialized_maps);
      if (field_type_map.is_null() || !IsMap(field_type_map)) return Map();
      type = FieldType::Class(Handle<Map>(field_type_map, isolate), isolate);
    } else {
      if (((details >> 12) & 0xFF) >= deserialized_maps.size()) return Map();
      Tagged<Map> field_type_map = deserialized_maps[(details >> 12) & 0xFF];
      if (field_type_map.is_null()) return Map();
      type = FieldType::Class(Handle<Map>(field_type_map, isolate), isolate);
    }
    Tagged<Map> maybe_transition =
        TransitionsAccessor(isolate, *transition_map)
            .SearchTransition(*str, PropertyKind::kData, attributes);
    if (!maybe_transition.is_null()) {
      transition_map = Handle<Map>(maybe_transition, isolate);
      Tagged<DescriptorArray> descs = transition_map->instance_descriptors();
      if ((details & 1) == 0 &&
          descs->GetDetails(InternalIndex(i)).constness() ==
              PropertyConstness::kConst) {
        Descriptor d = Descriptor::DataField(
            Handle<Name>(descs->GetKey(InternalIndex(i)), isolate),
            descs->GetFieldIndex(InternalIndex(i)),
            descs->GetDetails(InternalIndex(i)).attributes(),
            PropertyConstness::kMutable,
            descs->GetDetails(InternalIndex(i)).representation(),
            Map::WrapFieldType(Handle<FieldType>(
                descs->GetFieldType(InternalIndex(i)), isolate)));
        descs->Replace(InternalIndex(i), &d);
      }
      continue;
    }
    PropertyConstness constness =
        (details & 1) ? PropertyConstness::kConst : PropertyConstness::kMutable;
    Representation::Kind kind =
        static_cast<Representation::Kind>(details >> 28);
    Representation representation = Representation::FromKind(kind);
    MaybeHandle<Map> maybe_map =
        Map::CopyWithField(isolate, transition_map, str, type, attributes,
                           constness, representation, flag);
    if (!maybe_map.ToHandle(&transition_map)) return Map();
  }
  deserialized_maps.push_back(*transition_map);
  return *transition_map;
}

bool DeserializeFeedbackVector(
    Isolate* isolate, Tagged<FeedbackVector> vector,
    Tagged<JSFunction> function, Tagged<FixedUInt32Array> array,
    int* data_index, base::SmallVector<Tagged<Map>, 8>& deserialized_maps);

bool SerializeJSFunction(Isolate* isolate, uint32_t** buffer, int* buffer_index,
                         int* buffer_length, Tagged<JSFunction> function,
                         Tagged<JSFunction> host_function) {
  if (function == *host_function) {
    AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFF);
    return true;
  }
  Handle<NativeContext> native_context = isolate->native_context();
  for (int i = 0, length = native_context->length(); i < length; i++) {
    if (function == native_context->get(i)) {
      AppendInt(buffer, buffer_index, buffer_length, i);
      return true;
    }
  }
  Tagged<Context> context = host_function->context();
  for (int i = 0; !IsNativeContext(context); i++) {
    for (int j = 2, length = context->length(); j < length; j++) {
      if (context->get(j) == function) {
        AppendInt(buffer, buffer_index, buffer_length,
                  1 << 28 | i << 24 | j << 12);
        return true;
      }
      if (!IsJSObject(context->get(j))) continue;
      Tagged<JSObject> obj = JSObject::cast(context->get(j));
      if (obj->map()->instance_type() != JS_OBJECT_TYPE) continue;
      if (!obj->HasFastProperties()) continue;
      Tagged<DescriptorArray> descs = obj->map()->instance_descriptors();
      for (InternalIndex k : obj->map()->IterateOwnDescriptors()) {
        PropertyDetails details = descs->GetDetails(k);
        if (details.location() != PropertyLocation::kField) continue;
        FieldIndex field_index = FieldIndex::ForDetails(obj->map(), details);
        if (obj->RawFastPropertyAt(field_index) == function) {
          AppendInt(buffer, buffer_index, buffer_length,
                    4 << 28 | i << 24 | j << 12 | k.as_int());
          return true;
        }
      }
    }
    context = context->previous();
  }
  Builtin builtin_id = function->code(isolate)->builtin_id();
  if (builtin_id == Builtin::kArrayIsArray ||
      builtin_id == Builtin::kArrayIndexOf ||
      builtin_id == Builtin::kArrayPrototypePop ||
      builtin_id == Builtin::kArrayPrototypePush ||
      builtin_id == Builtin::kArrayPrototypeShift ||
      builtin_id == Builtin::kArrayPrototypeUnshift ||
      builtin_id == Builtin::kArrayPrototypeSlice ||
      builtin_id == Builtin::kArrayPrototypeSort ||
      builtin_id == Builtin::kArrayPrototypeSplice ||
      builtin_id == Builtin::kArrayPrototypeJoin ||
      builtin_id == Builtin::kArrayFilter ||
      builtin_id == Builtin::kFunctionPrototypeCall ||
      builtin_id == Builtin::kRegExpPrototypeTest ||
      builtin_id == Builtin::kObjectPrototypeHasOwnProperty ||
      builtin_id == Builtin::kObjectGetOwnPropertyDescriptor ||
      builtin_id == Builtin::kObjectGetOwnPropertyNames ||
      builtin_id == Builtin::kObjectSeal ||
      builtin_id == Builtin::kObjectCreate ||
      builtin_id == Builtin::kObjectGetPrototypeOf ||
      builtin_id == Builtin::kObjectIsExtensible ||
      builtin_id == Builtin::kObjectKeys ||
      builtin_id == Builtin::kStringPrototypeSplit ||
#ifdef V8_INTL_SUPPORT
      builtin_id == Builtin::kStringPrototypeToLowerCaseIntl ||
#else
      builtin_id == Builtin::kStringPrototypeToLowerCase ||
#endif
      builtin_id == Builtin::kStringPrototypeTrim) {
    AppendInt(buffer, buffer_index, buffer_length,
              2 << 28 | static_cast<int>(builtin_id));
    return true;
  }
  Handle<JSGlobalObject> global(isolate->global_object());
  LookupIterator it(isolate, global,
                    Handle<Name>(function->shared()->Name(), isolate),
                    LookupIterator::OWN);
  if (it.IsFound()) {
    if (!IsString(function->shared()->Name())) return false;
    Tagged<String> function_name = String::cast(function->shared()->Name());
    if (!function_name->IsOneByteRepresentation()) return false;
    AppendInt(buffer, buffer_index, buffer_length, 3 << 28);
    AppendString(buffer, buffer_index, buffer_length, function_name);
    AppendInt(buffer, buffer_index, buffer_length,
              function->shared()->StartPosition());
    return true;
  }
  return false;
}

Tagged<JSFunction> FunctionInNativeContext(Tagged<JSObject> holder, int index) {
  PropertyDetails details =
      holder->map()->instance_descriptors()->GetDetails(InternalIndex(index));
  FieldIndex field_index = FieldIndex::ForDetails(holder->map(), details);
  return JSFunction::cast(holder->RawFastPropertyAt(field_index));
}

Tagged<JSFunction> DeserializeJSFunction(Isolate* isolate,
                                         Tagged<JSFunction> function,
                                         Tagged<FixedUInt32Array> array,
                                         int* data_index, uint32_t data) {
  if (data == 0xFFFFFFFF) return *function;
  if (data >> 28 == 0) {
    return JSFunction::cast(isolate->native_context()->get(data & 0xFFFFFFF));
  }
  if (data >> 28 == 1 || data >> 28 == 4) {
    int previous_context = (data >> 24) & 0xF;
    Tagged<Context> context = function->context();
    for (int i = 0; i < previous_context; i++) {
      context = context->previous();
      if (!IsContext(context)) return JSFunction();
    }
    Tagged<Object> object = context->get((data >> 12) & 0xFFF);
    if (data >> 28 == 1) {
      if (!IsJSFunction(object)) return JSFunction();
      return JSFunction::cast(object);
    } else if (data >> 28 == 4) {
      if (!IsJSObject(object)) return JSFunction();
      Tagged<JSObject> obj = JSObject::cast(object);
      if (obj->map()->instance_type() != JS_OBJECT_TYPE) return JSFunction();
      if (!obj->HasFastProperties()) return JSFunction();
      Tagged<DescriptorArray> descs = obj->map()->instance_descriptors();
      InternalIndex index(data & 0xFFF);
      PropertyDetails details = descs->GetDetails(index);
      if (details.location() != PropertyLocation::kField) return JSFunction();
      FieldIndex field_index = FieldIndex::ForDetails(obj->map(), details);
      Tagged<Object> obj2 = obj->RawFastPropertyAt(field_index);
      if (!IsJSFunction(obj2)) return JSFunction();
      return JSFunction::cast(obj2);
    }
  }
  if (data >> 28 == 2) {
    int builtin_id = data & 0xFFFFFFF;
    Handle<NativeContext> native_context = isolate->native_context();
    switch (builtin_id) {
      case static_cast<int>(Builtin::kArrayIsArray):
        return FunctionInNativeContext(native_context->array_function(), 5);
      case static_cast<int>(Builtin::kArrayIndexOf):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 20);
      case static_cast<int>(Builtin::kArrayPrototypePop):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 11);
      case static_cast<int>(Builtin::kArrayPrototypePush):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 12);
      case static_cast<int>(Builtin::kArrayPrototypeShift):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 14);
      case static_cast<int>(Builtin::kArrayPrototypeUnshift):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 15);
      case static_cast<int>(Builtin::kArrayPrototypeSlice):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 16);
      case static_cast<int>(Builtin::kArrayPrototypeSort):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 17);
      case static_cast<int>(Builtin::kArrayPrototypeSplice):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 18);
      case static_cast<int>(Builtin::kArrayPrototypeJoin):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 21);
      case static_cast<int>(Builtin::kArrayFilter):
        return FunctionInNativeContext(
            native_context->initial_array_prototype(), 27);
      case static_cast<int>(Builtin::kFunctionPrototypeCall):
        return FunctionInNativeContext(native_context->function_prototype(), 7);
      case static_cast<int>(Builtin::kRegExpPrototypeTest):
        return FunctionInNativeContext(native_context->regexp_prototype(), 13);
      case static_cast<int>(Builtin::kObjectPrototypeHasOwnProperty):
        return FunctionInNativeContext(
            native_context->initial_object_prototype(), 3);
      case static_cast<int>(Builtin::kObjectGetOwnPropertyDescriptor):
        return FunctionInNativeContext(native_context->object_function(), 4);
      case static_cast<int>(Builtin::kObjectGetOwnPropertyNames):
        return FunctionInNativeContext(native_context->object_function(), 6);
      case static_cast<int>(Builtin::kObjectSeal):
        return FunctionInNativeContext(native_context->object_function(), 11);
      case static_cast<int>(Builtin::kObjectCreate):
        return FunctionInNativeContext(native_context->object_function(), 12);
      case static_cast<int>(Builtin::kObjectGetPrototypeOf):
        return FunctionInNativeContext(native_context->object_function(), 16);
      case static_cast<int>(Builtin::kObjectIsExtensible):
        return FunctionInNativeContext(native_context->object_function(), 18);
      case static_cast<int>(Builtin::kObjectKeys):
        return FunctionInNativeContext(native_context->object_function(), 21);
      case static_cast<int>(Builtin::kStringPrototypeSplit):
        return FunctionInNativeContext(
            native_context->initial_string_prototype(), 33);
#ifdef V8_INTL_SUPPORT
      case static_cast<int>(Builtin::kStringPrototypeToLowerCaseIntl):
#else
      case static_cast<int>(Builtin::kStringPrototypeToLowerCase):
#endif
        return FunctionInNativeContext(
            native_context->initial_string_prototype(), 49);
      case static_cast<int>(Builtin::kStringPrototypeTrim):
        return FunctionInNativeContext(
            native_context->initial_string_prototype(), 42);
      default:
        return JSFunction();
    }
  }
  if (data >> 28 == 3) {
    return DeserializeGlobalJSFunction(isolate, function, array, data_index);
  }
  return JSFunction();
}

Tagged<JSFunction> DeserializeCallee(
    Isolate* isolate, Tagged<JSFunction> function,
    Tagged<FixedUInt32Array> array, int* data_index,
    base::SmallVector<Tagged<Map>, 8>& deserialized_maps) {
  uint32_t tmp_data = array->get((*data_index)++);
  uint32_t tmp_data2 = array->get((*data_index)++);
  Tagged<JSFunction> callee =
      DeserializeJSFunction(isolate, function, array, data_index, tmp_data2);
  if (callee.is_null()) return callee;
  if (tmp_data & 1) {
    IsCompiledScope is_compiled_scope;
    if (!callee->shared()->HasBytecodeArray()) {
      if (!Compiler::Compile(isolate, Handle<JSFunction>(callee, isolate),
                             Compiler::KEEP_EXCEPTION, &is_compiled_scope)) {
        return JSFunction();
      }
    } else {
      is_compiled_scope = callee->shared()->is_compiled_scope(isolate);
    }
    JSFunction::EnsureFeedbackVector(
        isolate, handle<JSFunction>(callee, isolate), &is_compiled_scope);
    if (!DeserializeFeedbackVector(isolate, callee->feedback_vector(), callee,
                                   array, data_index, deserialized_maps)) {
      return JSFunction();
    }
  }
  return callee;
}

bool SerializePropertyCell(Isolate* isolate, uint32_t** buffer,
                           int* buffer_index, int* buffer_length,
                           Tagged<PropertyCell> property_cell,
                           Tagged<JSFunction> function) {
  AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 9 << 24);
  Tagged<String> property_cell_name = String::cast(property_cell->name());
  if (!property_cell_name->IsOneByteRepresentation()) return false;
  AppendString(buffer, buffer_index, buffer_length, property_cell_name);
  AppendInt(buffer, buffer_index, buffer_length,
            Smi::ToInt(property_cell->property_details_raw()));
  if (!IsJSFunction(property_cell->value()) ||
      !SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                           JSFunction::cast(property_cell->value()),
                           function)) {
    return false;
  }
  return true;
}

Tagged<PropertyCell> DeserializePropertyCell(Isolate* isolate,
                                             Tagged<JSFunction> function,
                                             Tagged<FixedUInt32Array> array,
                                             int* data_index) {
  int str_length = array->get((*data_index)++);
  int str_length_with_padding =
      str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
  char* str_char = new char[str_length_with_padding];
  for (int i = 0; i < str_length_with_padding / 4; i++) {
    *reinterpret_cast<uint32_t*>(str_char + i * 4) =
        array->get((*data_index)++);
  }
  Handle<String> name = isolate->factory()->InternalizeString(str_char);
  PropertyDetails details(Smi::FromInt(array->get((*data_index)++)));
  uint32_t index = array->get((*data_index)++);
  Tagged<Object> value_object =
      DeserializeJSFunction(isolate, function, array, data_index, index);
  return *isolate->factory()->NewPropertyCell(
      name, details, Handle<Object>(value_object, isolate));
}

bool SerializeLoadHandler(Isolate* isolate, uint32_t** buffer,
                          int* buffer_index, int* buffer_length,
                          Tagged<Map> lookup_start_object_map,
                          Tagged<LoadHandler> load_handler,
                          Tagged<JSFunction> function) {
  if (load_handler->data_field_count() != 1) return false;
  if (!IsSmi(load_handler->smi_handler())) return false;
  if (lookup_start_object_map->elements_kind() ==
          ElementsKind::PACKED_ELEMENTS &&
      LoadHandler::GetHandlerKind(Smi::cast(load_handler->smi_handler())) ==
          LoadHandler::Kind::kConstantFromPrototype) {
    return false;
  }
  if (load_handler->validity_cell() !=
      *Map::GetOrCreatePrototypeChainValidityCell(
          Handle<Map>(lookup_start_object_map, isolate), isolate))
    return false;
  AppendInt(buffer, buffer_index, buffer_length,
            1 << 31 | 12 << 24 | load_handler->data_field_count());
  AppendInt(buffer, buffer_index, buffer_length,
            Smi::ToInt(load_handler->smi_handler()));
  Tagged<HeapObject> data1;
  if (!load_handler->data1()->GetHeapObjectIfWeak(&data1)) return false;
  if (!IsJSFunction(data1) ||
      !SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                           JSFunction::cast(data1), function)) {
    return false;
  }
  return true;
}

Tagged<LoadHandler> DeserializeLoadHandler(Isolate* isolate,
                                           Tagged<JSFunction> function,
                                           Tagged<Map> map, uint32_t slot_data,
                                           Tagged<FixedUInt32Array> data_array,
                                           int* data_index) {
  Tagged<Smi> smi_handler = Smi::FromInt(data_array->get((*data_index)++));
  Tagged<JSFunction> data1 =
      DeserializeJSFunction(isolate, function, data_array, data_index,
                            data_array->get((*data_index)++));
  if (data1.is_null()) return LoadHandler();
  Handle<LoadHandler> handler =
      isolate->factory()->NewLoadHandler(slot_data & 0xFFFFFF);
  handler->set_smi_handler(smi_handler);
  handler->set_validity_cell(*Map::GetOrCreatePrototypeChainValidityCell(
      Handle<Map>(map, isolate), isolate));
  handler->set_data1(HeapObjectReference::Weak(data1));
  return *handler;
}

Tagged<WeakFixedArray> DeserializeWeakFixedArray(
    Isolate* isolate, Tagged<JSFunction> function, uint32_t slot_data,
    Tagged<FixedUInt32Array> data_array, int* data_index,
    base::SmallVector<Tagged<Map>, 8>& deserialized_maps) {
  int weak_fixed_array_length = slot_data & 0xFFFFFF;
  (*data_index)++;
  Handle<WeakFixedArray> array = isolate->factory()->NewWeakFixedArray(
      weak_fixed_array_length, AllocationType::kOld);
  Tagged<Map> map;
  for (int i = 0; i < weak_fixed_array_length; i++) {
    uint32_t tmp_data = data_array->get(*data_index);
    if (tmp_data >> 31 == 0) {
      array->set(i, MaybeObject::FromSmi(Smi::FromInt(tmp_data)));
      (*data_index)++;
    } else if (((tmp_data >> 24) & 0x7F) == 12) {
      (*data_index)++;
      Tagged<LoadHandler> load_handler = DeserializeLoadHandler(
          isolate, function, map, tmp_data, data_array, data_index);
      if (load_handler.is_null()) return WeakFixedArray();
      array->set(i, HeapObjectReference::Strong(load_handler));
    } else if (((tmp_data >> 24) & 0x7F) == 13) {
      array->set(i, HeapObjectReference::Strong(isolate->builtins()->code(
                        static_cast<Builtin>(tmp_data & 0xFFFFFF))));
      (*data_index)++;
    } else {
      map = DeserializeMap(isolate, function, data_array, data_index,
                           deserialized_maps);
      if (map.is_null()) return WeakFixedArray();
      array->set(i, HeapObjectReference::Weak(map));
    }
  }
  return *array;
}

bool SerializeFeedbackVector(
    Isolate* isolate, uint32_t** buffer, int* buffer_index, int* buffer_length,
    Tagged<FeedbackVector> vector, Tagged<JSFunction> function,
    OptimizedCompilationInfo::InlinedFunctionList& inlined_functions,
    base::SmallVector<Tagged<Map>, 8>& serialized_maps,
    base::SmallVector<Tagged<JSFunction>, 8>& serialized_functions) {
  AppendInt(buffer, buffer_index, buffer_length, vector->invocation_count());
  for (int i = 0, length = vector->length(); i < length; i++) {
    FeedbackSlot slot = vector->ToSlot(i);
    MaybeObject maybe_object = vector->Get(slot);
    Tagged<Smi> smi;
    Tagged<HeapObject> heap_object;
    if (maybe_object->ToSmi(&smi)) {
      AppendInt(buffer, buffer_index, buffer_length, smi.value());
    } else if (maybe_object->IsCleared()) {
      AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFD);
    } else if (maybe_object->GetHeapObjectIfWeak(&heap_object)) {
      if (IsMap(heap_object)) {
        if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                          Map::cast(heap_object), function, serialized_maps)) {
          return false;
        }
      } else if (IsJSFunction(heap_object)) {
        Tagged<JSFunction> callee = JSFunction::cast(heap_object);
        serialized_functions.push_back(function);
        bool serialized_function = false;
        for (size_t i = 0, size = serialized_functions.size(); i < size; i++) {
          if (callee == serialized_functions[i]) serialized_function = true;
        }
        bool inlined_function = false;
        for (size_t i = 0, size = inlined_functions.size(); i < size; i++) {
          if (callee->shared() == *inlined_functions[i].shared_info &&
              callee->shared() != function->shared()) {
            inlined_function = true;
            break;
          }
        }
        AppendInt(
            buffer, buffer_index, buffer_length,
            1 << 31 | 7 << 24 | (inlined_function & !serialized_function));
        if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                                 callee, function)) {
          return false;
        }
        if (inlined_function && !serialized_function &&
            callee->has_feedback_vector()) {
          if (!SerializeFeedbackVector(isolate, buffer, buffer_index,
                                       buffer_length, callee->feedback_vector(),
                                       callee, inlined_functions,
                                       serialized_maps, serialized_functions)) {
            return false;
          }
        }
        FeedbackNexus nexus(vector, slot);
        if (nexus.kind() == FeedbackSlotKind::kCall && !inlined_function) {
          AppendInt(buffer, buffer_index, buffer_length, 0);
          i++;
        }
      } else if (IsCode(heap_object)) {
        FeedbackNexus nexus(vector, slot);
        if (nexus.kind() == FeedbackSlotKind::kJumpLoop) {
          Tagged<Code> code = Code::cast(heap_object);
          if (code->kind() == CodeKind::MAGLEV) {
            AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFB);
          } else if (code->kind() == CodeKind::TURBOFAN) {
            AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFC);
          }
        } else {
          return false;
        }
      } else if (IsPropertyCell(heap_object)) {
        if (!SerializePropertyCell(isolate, buffer, buffer_index, buffer_length,
                                   PropertyCell::cast(heap_object), function)) {
          return false;
        }
      } else {
        return false;
      }
    } else if (maybe_object->GetHeapObjectIfStrong(&heap_object)) {
      if (heap_object == *isolate->factory()->uninitialized_symbol()) {
        AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFE);
      } else if (IsCode(heap_object) && Code::cast(heap_object)->builtin_id() !=
                                            Builtin::kNoBuiltinId) {
        AppendInt(
            buffer, buffer_index, buffer_length,
            1 << 31 | 2 << 24 |
                static_cast<int32_t>(Code::cast(heap_object)->builtin_id()));
      } else if (IsWeakFixedArray(heap_object)) {
        Tagged<WeakFixedArray> array = WeakFixedArray::cast(heap_object);
        int array_length = array->length();
        AppendInt(buffer, buffer_index, buffer_length,
                  1 << 31 | 5 << 24 | array_length);
        for (int j = 0; j < array_length; j++) {
          MaybeObject maybe_object_in_array = array->get(j);
          Tagged<Smi> smi_in_array;
          Tagged<HeapObject> heap_object_in_array;
          if (maybe_object_in_array.ToSmi(&smi_in_array)) {
            AppendInt(buffer, buffer_index, buffer_length,
                      smi_in_array.value());
          } else if (maybe_object_in_array.GetHeapObjectIfWeak(
                         &heap_object_in_array)) {
            if (IsMap(heap_object_in_array)) {
              if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                                Map::cast(heap_object_in_array), function,
                                serialized_maps)) {
                return false;
              }
            } else {
              return false;
            }
          } else if (maybe_object_in_array.GetHeapObjectIfStrong(
                         &heap_object_in_array)) {
            if (IsLoadHandler(heap_object_in_array)) {
              if (j == 0) return false;
              MaybeObject last_maybe_object_in_array = array->get(j - 1);
              Tagged<HeapObject> last_heap_object_in_array;
              if (!last_maybe_object_in_array->GetHeapObjectIfWeak(
                      &last_heap_object_in_array) ||
                  !IsMap(last_heap_object_in_array)) {
                return false;
              }
              if (!SerializeLoadHandler(
                      isolate, buffer, buffer_index, buffer_length,
                      Map::cast(last_heap_object_in_array),
                      LoadHandler::cast(heap_object_in_array), function)) {
                return false;
              }
            } else if (IsCode(heap_object_in_array)) {
              Tagged<Code> code = Code::cast(heap_object_in_array);
              if (!code->is_builtin()) return false;
              AppendInt(buffer, buffer_index, buffer_length,
                        1 << 31 | 13 << 24 |
                            static_cast<uint32_t>(code->builtin_id()));
            } else {
              return false;
            }
          } else {
            return false;
          }
        }
      } else if (heap_object == ReadOnlyRoots(isolate).megamorphic_symbol()) {
        AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFA);
      } else if (IsString(heap_object)) {
        Tagged<String> str_obj = String::cast(heap_object);
        if (!str_obj->IsOneByteRepresentation()) return false;
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 11 << 24);
        AppendString(buffer, buffer_index, buffer_length, str_obj);
      } else if (IsLoadHandler(heap_object)) {
        if (i == 0) return false;
        MaybeObject last_maybe_object = vector->Get(vector->ToSlot(i - 1));
        Tagged<HeapObject> last_heap_object;
        if (!last_maybe_object->GetHeapObjectIfWeak(&last_heap_object) ||
            !IsMap(last_heap_object)) {
          return false;
        }
        if (!SerializeLoadHandler(isolate, buffer, buffer_index, buffer_length,
                                  Map::cast(last_heap_object),
                                  LoadHandler::cast(heap_object), function)) {
          return false;
        }
      } else {
        return false;
      }
    } else {
      UNREACHABLE();
    }
  }
  return true;
}

bool DeserializeFeedbackVector(
    Isolate* isolate, Tagged<FeedbackVector> vector,
    Tagged<JSFunction> function, Tagged<FixedUInt32Array> data_array,
    int* data_index, base::SmallVector<Tagged<Map>, 8>& deserialized_maps) {
  vector->set_invocation_count(data_array->get((*data_index)++));
  FeedbackMetadataIterator iter(vector->metadata());
  while (iter.HasNext()) {
    FeedbackSlot slot = iter.Next();
    FeedbackNexus nexus(vector, slot);
    uint32_t slot_data = data_array->get(*data_index);
    if (iter.entry_size() == 2) {
      if (slot_data == 0xFFFFFFFD || slot_data == 0xFFFFFFFE) {
        *data_index += 2;
        continue;
      }
      if (slot_data == 0xFFFFFFFA) {
        (*data_index)++;
        uint32_t tmp_data = data_array->get((*data_index)++);
        nexus.SetFeedback(MaybeObject::FromObject(
                              *FeedbackVector::MegamorphicSentinel(isolate)),
                          UPDATE_WRITE_BARRIER, Smi::FromInt(tmp_data));
      } else if (((slot_data >> 24) & 0x7F) == 5) {  // WeakFixedArray
        Tagged<WeakFixedArray> array =
            DeserializeWeakFixedArray(isolate, function, slot_data, data_array,
                                      data_index, deserialized_maps);
        if (array.is_null()) return false;
        nexus.SetFeedback(array, UPDATE_WRITE_BARRIER,
                          MaybeObject::FromObject(
                              *isolate->factory()->uninitialized_symbol()),
                          SKIP_WRITE_BARRIER);
        (*data_index)++;
      } else if (((slot_data >> 24) & 0x7F) == 7) {
        Tagged<JSFunction> callee = DeserializeCallee(
            isolate, function, data_array, data_index, deserialized_maps);
        if (callee.is_null()) return false;
        nexus.SetFeedback(HeapObjectReference::Weak(callee),
                          UPDATE_WRITE_BARRIER,
                          Smi::FromInt(data_array->get((*data_index)++)));
      } else if (((slot_data >> 24) & 0x7F) == 9) {
        (*data_index)++;
        Tagged<PropertyCell> cell =
            DeserializePropertyCell(isolate, function, data_array, data_index);
        if (cell.is_null()) return false;
        if (data_array->get(*data_index) == 0xFFFFFFFE) {
          nexus.SetFeedback(HeapObjectReference::Weak(cell),
                            UPDATE_WRITE_BARRIER,
                            *isolate->factory()->uninitialized_symbol());
        } else {
          nexus.SetFeedback(HeapObjectReference::Weak(cell),
                            UPDATE_WRITE_BARRIER,
                            Smi::FromInt(data_array->get(*data_index)));
        }
        (*data_index)++;
      } else if (((slot_data >> 24) & 0x7F) == 11) {
        (*data_index)++;
        int str_length = data_array->get((*data_index)++);
        int str_length_with_padding =
            str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
        char* str_char = new char[str_length_with_padding];
        for (int i = 0; i < str_length_with_padding / 4; i++) {
          *reinterpret_cast<uint32_t*>(str_char + i * 4) =
              data_array->get((*data_index)++);
        }
        Handle<String> str = isolate->factory()->InternalizeString(str_char);
        slot_data = data_array->get(*data_index);
        Tagged<WeakFixedArray> array =
            DeserializeWeakFixedArray(isolate, function, slot_data, data_array,
                                      data_index, deserialized_maps);
        if (array.is_null()) return false;
        nexus.SetFeedback(HeapObjectReference::Weak(*str), UPDATE_WRITE_BARRIER,
                          array);
      } else {  // Map
        Tagged<Map> map = DeserializeMap(isolate, function, data_array,
                                         data_index, deserialized_maps);
        if (map.is_null()) return false;
        uint32_t tmp_data = data_array->get(*data_index);
        if (!(tmp_data >> 31)) {  // Smi
          nexus.SetFeedback(HeapObjectReference::Weak(map),
                            UPDATE_WRITE_BARRIER, Smi::FromInt(tmp_data));
          (*data_index)++;
        } else if (((tmp_data >> 24) & 0x7F) == 2) {  // builtin handler
          nexus.SetFeedback(
              HeapObjectReference::Weak(map), UPDATE_WRITE_BARRIER,
              HeapObjectReference::Strong(isolate->builtins()->code(
                  static_cast<Builtin>(tmp_data & 0xFFFFFF))));
          (*data_index)++;
        } else if (((tmp_data >> 24) & 0x7F) == 12) {
          (*data_index)++;
          Tagged<LoadHandler> load_handler = DeserializeLoadHandler(
              isolate, function, map, tmp_data, data_array, data_index);
          if (load_handler.is_null()) return false;
          nexus.SetFeedback(HeapObjectReference::Weak(map),
                            UPDATE_WRITE_BARRIER, load_handler);
        } else {
          Tagged<Map> extra_map = DeserializeMap(isolate, function, data_array,
                                                 data_index, deserialized_maps);
          if (extra_map.is_null()) return false;
          nexus.SetFeedback(HeapObjectReference::Weak(map),
                            UPDATE_WRITE_BARRIER,
                            HeapObjectReference::Weak(extra_map));
        }
      }
    } else if (slot_data >> 31) {
      if (slot_data == 0xFFFFFFFD || slot_data == 0xFFFFFFFE) {
        (*data_index)++;
        continue;
      }
      if (slot_data == 0xFFFFFFFB) {
        (*data_index)++;
        continue;
      }
      if (slot_data == 0xFFFFFFFC) {
        (*data_index)++;
        continue;
      }
      if (slot_data == 0xFFFFFFFA) {
        (*data_index)++;
        nexus.SetFeedback(HeapObjectReference::Weak(
                              *FeedbackVector::MegamorphicSentinel(isolate)),
                          UPDATE_WRITE_BARRIER);
      }
      if (((slot_data >> 24) & 0x7F) == 7) {
        Tagged<JSFunction> callee = DeserializeCallee(
            isolate, function, data_array, data_index, deserialized_maps);
        if (callee.is_null()) return false;
        nexus.SetFeedback(HeapObjectReference::Weak(callee),
                          UPDATE_WRITE_BARRIER);
      }
    } else {
      nexus.SetFeedback(Smi::FromInt(data_array->get((*data_index)++)));
    }
  }
  return true;
}

bool FeedbackVector::Serialize(
    Isolate* isolate, Tagged<JSFunction> function,
    OptimizedCompilationInfo::InlinedFunctionList& inlined_functions,
    int instruction_size) {
  if (v8_flags.allow_natives_syntax) return false;
  int buffer_length = 256;
  uint32_t* buffer = new uint32_t[buffer_length];
  int buffer_index = 0;
  AppendInt(&buffer, &buffer_index, &buffer_length, instruction_size);
  base::SmallVector<Tagged<Map>, 8> serialized_maps;
  base::SmallVector<Tagged<JSFunction>, 8> serialized_functions;
  if (SerializeFeedbackVector(isolate, &buffer, &buffer_index, &buffer_length,
                              *this, *function, inlined_functions,
                              serialized_maps, serialized_functions)) {
    Handle<FixedUInt32Array> array =
        FixedUInt32Array::New(isolate, buffer_index);
    for (int i = 0; i < buffer_index; i++) {
      array->set(i, buffer[i]);
    }
    function->shared()->set_feedback_data(*array, kReleaseStore);
    delete[] buffer;
    return true;
  }
  delete[] buffer;
  return false;
}

void FeedbackVector::Deserialize(Isolate* isolate,
                                 Tagged<JSFunction> function) {
  Tagged<FixedUInt32Array> array =
      FixedUInt32Array::cast(function->shared()->feedback_data());
  int data_index = 1;
  base::SmallVector<Tagged<Map>, 8> deserialized_maps;
  if (function->feedback_vector()->length() > 0) {
    if (!DeserializeFeedbackVector(isolate, function->feedback_vector(),
                                   function, array, &data_index,
                                   deserialized_maps)) {
      function->shared()->set_cached_tiering_decision_by_serialization(
          CachedTieringDecisionBySerialization::kNormal);
      return;
    }
  }
  if (function->shared()->cached_tiering_decision_by_serialization() ==
      CachedTieringDecisionBySerialization::kRightNowTurbofan) {
    function->MarkForOptimization(isolate, CodeKind::TURBOFAN,
                                  ConcurrencyMode::kConcurrent);
  } else {
    function->MarkForOptimization(isolate, CodeKind::MAGLEV,
                                  ConcurrencyMode::kConcurrent);
  }
}

void FeedbackVector::SetOptimizedCode(IsolateForSandbox isolate,
                                      Tagged<Code> code) {
  DCHECK(CodeKindIsOptimizedJSFunction(code->kind()));
  int32_t state = flags();
  // Skip setting optimized code if it would cause us to tier down.
  if (!has_optimized_code()) {
    state = MaybeHasTurbofanCodeBit::update(state, false);
  } else if (!CodeKindCanTierUp(optimized_code(isolate)->kind()) ||
             optimized_code(isolate)->kind() > code->kind()) {
    if (!v8_flags.stress_concurrent_inlining_attach_code &&
        !optimized_code(isolate)->marked_for_deoptimization()) {
      return;
    }
    // If we fall through, we may be tiering down. This is fine since we only do
    // that when the current code is marked for deoptimization, or because we're
    // stress testing.
    state = MaybeHasTurbofanCodeBit::update(state, false);
  }
  // TODO(mythria): We could see a CompileOptimized state here either from
  // tests that use %OptimizeFunctionOnNextCall, --always-turbofan or because we
  // re-mark the function for non-concurrent optimization after an OSR. We
  // should avoid these cases and also check that marker isn't
  // TieringState::kRequestTurbofan*.
  set_maybe_optimized_code(HeapObjectReference::Weak(code->wrapper()));
  // TODO(leszeks): Reconsider whether this could clear the tiering state vs.
  // the callers doing so.
  state = TieringStateBits::update(state, TieringState::kNone);
  if (code->is_maglevved()) {
    DCHECK(!MaybeHasTurbofanCodeBit::decode(state));
    state = MaybeHasMaglevCodeBit::update(state, true);
  } else {
    DCHECK(code->is_turbofanned());
    state = MaybeHasTurbofanCodeBit::update(state, true);
    state = MaybeHasMaglevCodeBit::update(state, false);
  }
  set_flags(state);
}

void FeedbackVector::ClearOptimizedCode() {
  DCHECK(has_optimized_code());
  DCHECK(maybe_has_maglev_code() || maybe_has_turbofan_code());
  set_maybe_optimized_code(HeapObjectReference::ClearedValue(GetIsolate()));
  set_maybe_has_maglev_code(false);
  set_maybe_has_turbofan_code(false);
}

void FeedbackVector::SetOptimizedOsrCode(Isolate* isolate, FeedbackSlot slot,
                                         Tagged<Code> code) {
  DCHECK(CodeKindIsOptimizedJSFunction(code->kind()));
  DCHECK(!slot.IsInvalid());
  auto current = GetOptimizedOsrCode(isolate, slot);
  if (V8_UNLIKELY(current && current.value()->kind() > code->kind())) {
    return;
  }
  Set(slot, HeapObjectReference::Weak(code->wrapper()));
  set_maybe_has_optimized_osr_code(true, code->kind());
}

void FeedbackVector::reset_tiering_state() {
  set_tiering_state(TieringState::kNone);
}

void FeedbackVector::set_tiering_state(TieringState state) {
  int32_t new_flags = flags();
  new_flags = TieringStateBits::update(new_flags, state);
  set_flags(new_flags);
}

void FeedbackVector::reset_flags() {
  set_flags(TieringStateBits::encode(TieringState::kNone) |
            LogNextExecutionBit::encode(false) |
            MaybeHasMaglevCodeBit::encode(false) |
            MaybeHasTurbofanCodeBit::encode(false) |
            OsrTieringStateBit::encode(TieringState::kNone) |
            MaybeHasMaglevOsrCodeBit::encode(false) |
            MaybeHasTurbofanOsrCodeBit::encode(false));
}

TieringState FeedbackVector::osr_tiering_state() {
  return OsrTieringStateBit::decode(flags());
}

void FeedbackVector::set_osr_tiering_state(TieringState marker) {
  DCHECK(marker == TieringState::kNone || marker == TieringState::kInProgress);
  static_assert(TieringState::kNone <= OsrTieringStateBit::kMax);
  static_assert(TieringState::kInProgress <= OsrTieringStateBit::kMax);
  int32_t state = flags();
  state = OsrTieringStateBit::update(state, marker);
  set_flags(state);
}

void FeedbackVector::EvictOptimizedCodeMarkedForDeoptimization(
    Isolate* isolate, Tagged<SharedFunctionInfo> shared, const char* reason) {
  MaybeObject slot = maybe_optimized_code();
  if (slot->IsCleared()) {
    set_maybe_has_maglev_code(false);
    set_maybe_has_turbofan_code(false);
    return;
  }

  Tagged<Code> code = CodeWrapper::cast(slot.GetHeapObject())->code(isolate);
  if (code->marked_for_deoptimization()) {
    Deoptimizer::TraceEvictFromOptimizedCodeCache(isolate, shared, reason);
    ClearOptimizedCode();
  }
}

bool FeedbackVector::ClearSlots(Isolate* isolate, ClearBehavior behavior) {
  if (!shared_function_info()->HasFeedbackMetadata()) return false;
  MaybeObject uninitialized_sentinel = MaybeObject::FromObject(
      FeedbackVector::RawUninitializedSentinel(isolate));

  bool feedback_updated = false;
  FeedbackMetadataIterator iter(metadata());
  while (iter.HasNext()) {
    FeedbackSlot slot = iter.Next();

    MaybeObject obj = Get(slot);
    if (obj != uninitialized_sentinel) {
      FeedbackNexus nexus(*this, slot);
      feedback_updated |= nexus.Clear(behavior);
    }
  }
  return feedback_updated;
}

#ifdef V8_TRACE_FEEDBACK_UPDATES

// static
void FeedbackVector::TraceFeedbackChange(Isolate* isolate,
                                         Tagged<FeedbackVector> vector,
                                         FeedbackSlot slot,
                                         const char* reason) {
  int slot_count = vector->metadata()->slot_count();
  StdoutStream os;
  if (slot.IsInvalid()) {
    os << "[Feedback slots in ";
  } else {
    FeedbackSlotKind kind = vector->metadata()->GetKind(slot);
    os << "[Feedback slot " << slot.ToInt() << "/" << slot_count << " ("
       << FeedbackMetadata::Kind2String(kind) << ")"
       << " in ";
  }
  ShortPrint(vector->shared_function_info(), os);
  if (slot.IsInvalid()) {
    os << " updated - ";
  } else {
    os << " updated to ";
    vector->FeedbackSlotPrint(os, slot);
    os << " - ";
  }
  os << reason << "]" << std::endl;
}

#endif

MaybeObjectHandle NexusConfig::NewHandle(MaybeObject object) const {
  if (mode() == Mode::MainThread) {
    return handle(object, isolate_);
  }
  DCHECK_EQ(mode(), Mode::BackgroundThread);
  return handle(object, local_heap_);
}

template <typename T>
Handle<T> NexusConfig::NewHandle(Tagged<T> object) const {
  if (mode() == Mode::MainThread) {
    return handle(object, isolate_);
  }
  DCHECK_EQ(mode(), Mode::BackgroundThread);
  return handle(object, local_heap_);
}

void NexusConfig::SetFeedbackPair(Tagged<FeedbackVector> vector,
                                  FeedbackSlot start_slot, MaybeObject feedback,
                                  WriteBarrierMode mode,
                                  MaybeObject feedback_extra,
                                  WriteBarrierMode mode_extra) const {
  CHECK(can_write());
  CHECK_GT(vector->length(), start_slot.WithOffset(1).ToInt());
  base::SharedMutexGuard<base::kExclusive> shared_mutex_guard(
      isolate()->feedback_vector_access());
  vector->Set(start_slot, feedback, mode);
  vector->Set(start_slot.WithOffset(1), feedback_extra, mode_extra);
}

std::pair<MaybeObject, MaybeObject> NexusConfig::GetFeedbackPair(
    Tagged<FeedbackVector> vector, FeedbackSlot slot) const {
  base::SharedMutexGuardIf<base::kShared> scope(
      isolate()->feedback_vector_access(), mode() == BackgroundThread);
  MaybeObject feedback = vector->Get(slot);
  MaybeObject feedback_extra = vector->Get(slot.WithOffset(1));
  return std::make_pair(feedback, feedback_extra);
}

FeedbackNexus::FeedbackNexus(Handle<FeedbackVector> vector, FeedbackSlot slot)
    : vector_handle_(vector),
      slot_(slot),
      config_(NexusConfig::FromMainThread(
          vector.is_null() ? nullptr : vector->GetIsolate())) {
  kind_ = vector.is_null() ? FeedbackSlotKind::kInvalid : vector->GetKind(slot);
}

FeedbackNexus::FeedbackNexus(Tagged<FeedbackVector> vector, FeedbackSlot slot)
    : vector_(vector),
      slot_(slot),
      config_(NexusConfig::FromMainThread(
          vector.is_null() ? nullptr : vector->GetIsolate())) {
  kind_ = vector.is_null() ? FeedbackSlotKind::kInvalid : vector->GetKind(slot);
}

FeedbackNexus::FeedbackNexus(Handle<FeedbackVector> vector, FeedbackSlot slot,
                             const NexusConfig& config)
    : vector_handle_(vector),
      slot_(slot),
      kind_(vector->GetKind(slot, kAcquireLoad)),
      config_(config) {}

Handle<WeakFixedArray> FeedbackNexus::CreateArrayOfSize(int length) {
  DCHECK(config()->can_write());
  Handle<WeakFixedArray> array =
      GetIsolate()->factory()->NewWeakFixedArray(length);
  return array;
}

void FeedbackNexus::ConfigureUninitialized() {
  Isolate* isolate = GetIsolate();
  switch (kind()) {
    case FeedbackSlotKind::kStoreGlobalSloppy:
    case FeedbackSlotKind::kStoreGlobalStrict:
    case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
    case FeedbackSlotKind::kLoadGlobalInsideTypeof:
      SetFeedback(HeapObjectReference::ClearedValue(isolate),
                  SKIP_WRITE_BARRIER, UninitializedSentinel(),
                  SKIP_WRITE_BARRIER);
      break;
    case FeedbackSlotKind::kCloneObject:
    case FeedbackSlotKind::kCall:
      SetFeedback(UninitializedSentinel(), SKIP_WRITE_BARRIER, Smi::zero(),
                  SKIP_WRITE_BARRIER);
      break;
    case FeedbackSlotKind::kInstanceOf:
      SetFeedback(UninitializedSentinel(), SKIP_WRITE_BARRIER);
      break;
    case FeedbackSlotKind::kSetNamedSloppy:
    case FeedbackSlotKind::kSetNamedStrict:
    case FeedbackSlotKind::kSetKeyedSloppy:
    case FeedbackSlotKind::kSetKeyedStrict:
    case FeedbackSlotKind::kStoreInArrayLiteral:
    case FeedbackSlotKind::kDefineNamedOwn:
    case FeedbackSlotKind::kDefineKeyedOwn:
    case FeedbackSlotKind::kLoadProperty:
    case FeedbackSlotKind::kLoadKeyed:
    case FeedbackSlotKind::kHasKeyed:
    case FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral:
      SetFeedback(UninitializedSentinel(), SKIP_WRITE_BARRIER,
                  UninitializedSentinel(), SKIP_WRITE_BARRIER);
      break;
    case FeedbackSlotKind::kJumpLoop:
      SetFeedback(HeapObjectReference::ClearedValue(isolate),
                  SKIP_WRITE_BARRIER);
      break;
    default:
      UNREACHABLE();
  }
}

bool FeedbackNexus::Clear(ClearBehavior behavior) {
  bool feedback_updated = false;

  switch (kind()) {
    case FeedbackSlotKind::kCompareOp:
    case FeedbackSlotKind::kForIn:
    case FeedbackSlotKind::kBinaryOp:
      if (V8_LIKELY(behavior == ClearBehavior::kDefault)) {
        // We don't clear these, either.
      } else if (!IsCleared()) {
        DCHECK_EQ(behavior, ClearBehavior::kClearAll);
        SetFeedback(Smi::zero(), SKIP_WRITE_BARRIER);
        feedback_updated = true;
      }
      break;

    case FeedbackSlotKind::kLiteral:
      if (!IsCleared()) {
        SetFeedback(Smi::zero(), SKIP_WRITE_BARRIER);
        feedback_updated = true;
      }
      break;

    case FeedbackSlotKind::kSetNamedSloppy:
    case FeedbackSlotKind::kSetNamedStrict:
    case FeedbackSlotKind::kSetKeyedSloppy:
    case FeedbackSlotKind::kSetKeyedStrict:
    case FeedbackSlotKind::kStoreInArrayLiteral:
    case FeedbackSlotKind::kDefineNamedOwn:
    case FeedbackSlotKind::kDefineKeyedOwn:
    case FeedbackSlotKind::kLoadProperty:
    case FeedbackSlotKind::kLoadKeyed:
    case FeedbackSlotKind::kHasKeyed:
    case FeedbackSlotKind::kStoreGlobalSloppy:
    case FeedbackSlotKind::kStoreGlobalStrict:
    case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
    case FeedbackSlotKind::kLoadGlobalInsideTypeof:
    case FeedbackSlotKind::kCall:
    case FeedbackSlotKind::kInstanceOf:
    case FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral:
    case FeedbackSlotKind::kCloneObject:
    case FeedbackSlotKind::kJumpLoop:
      if (!IsCleared()) {
        ConfigureUninitialized();
        feedback_updated = true;
      }
      break;

    case FeedbackSlotKind::kInvalid:
      UNREACHABLE();
  }
  return feedback_updated;
}

bool FeedbackNexus::ConfigureMegamorphic() {
  DisallowGarbageCollection no_gc;
  Isolate* isolate = GetIsolate();
  MaybeObject sentinel = MegamorphicSentinel();
  if (GetFeedback() != sentinel) {
    SetFeedback(sentinel, SKIP_WRITE_BARRIER,
                HeapObjectReference::ClearedValue(isolate));
    return true;
  }

  return false;
}

void FeedbackNexus::ConfigureMegaDOM(const MaybeObjectHandle& handler) {
  DisallowGarbageCollection no_gc;
  MaybeObject sentinel = MegaDOMSentinel();

  SetFeedback(sentinel, SKIP_WRITE_BARRIER, *handler, UPDATE_WRITE_BARRIER);
}

bool FeedbackNexus::ConfigureMegamorphic(IcCheckType property_type) {
  DisallowGarbageCollection no_gc;
  MaybeObject sentinel = MegamorphicSentinel();
  MaybeObject maybe_extra =
      MaybeObject::FromSmi(Smi::FromInt(static_cast<int>(property_type)));

  auto feedback = GetFeedbackPair();
  bool update_required =
      feedback.first != sentinel || feedback.second != maybe_extra;
  if (update_required) {
    SetFeedback(sentinel, SKIP_WRITE_BARRIER, maybe_extra, SKIP_WRITE_BARRIER);
  }
  return update_required;
}

Tagged<Map> FeedbackNexus::GetFirstMap() const {
  FeedbackIterator it(this);
  if (!it.done()) {
    return it.map();
  }

  return Map();
}

InlineCacheState FeedbackNexus::ic_state() const {
  MaybeObject feedback, extra;
  std::tie(feedback, extra) = GetFeedbackPair();

  switch (kind()) {
    case FeedbackSlotKind::kLiteral:
      if (IsSmi(feedback)) return InlineCacheState::UNINITIALIZED;
      return InlineCacheState::MONOMORPHIC;

    case FeedbackSlotKind::kStoreGlobalSloppy:
    case FeedbackSlotKind::kStoreGlobalStrict:
    case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
    case FeedbackSlotKind::kLoadGlobalInsideTypeof:
    case FeedbackSlotKind::kJumpLoop: {
      if (IsSmi(feedback)) return InlineCacheState::MONOMORPHIC;

      DCHECK(feedback->IsWeakOrCleared());
      if (!feedback->IsCleared() || extra != UninitializedSentinel()) {
        return InlineCacheState::MONOMORPHIC;
      }
      return InlineCacheState::UNINITIALIZED;
    }

    case FeedbackSlotKind::kSetNamedSloppy:
    case FeedbackSlotKind::kSetNamedStrict:
    case FeedbackSlotKind::kSetKeyedSloppy:
    case FeedbackSlotKind::kSetKeyedStrict:
    case FeedbackSlotKind::kStoreInArrayLiteral:
    case FeedbackSlotKind::kDefineNamedOwn:
    case FeedbackSlotKind::kDefineKeyedOwn:
    case FeedbackSlotKind::kLoadProperty:
    case FeedbackSlotKind::kLoadKeyed:
    case FeedbackSlotKind::kHasKeyed: {
      if (feedback == UninitializedSentinel()) {
        return InlineCacheState::UNINITIALIZED;
      }
      if (feedback == MegamorphicSentinel()) {
        return InlineCacheState::MEGAMORPHIC;
      }
      if (feedback == MegaDOMSentinel()) {
        DCHECK(IsLoadICKind(kind()));
        return InlineCacheState::MEGADOM;
      }
      if (feedback->IsWeakOrCleared()) {
        // Don't check if the map is cleared.
        return InlineCacheState::MONOMORPHIC;
      }
      Tagged<HeapObject> heap_object;
      if (feedback.GetHeapObjectIfStrong(&heap_object)) {
        if (IsWeakFixedArray(heap_object)) {
          // Determine state purely by our structure, don't check if the maps
          // are cleared.
          return InlineCacheState::POLYMORPHIC;
        }
        if (IsName(heap_object)) {
          DCHECK(IsKeyedLoadICKind(kind()) || IsKeyedStoreICKind(kind()) ||
                 IsKeyedHasICKind(kind()) || IsDefineKeyedOwnICKind(kind()));
          Tagged<Object> extra_object = extra.GetHeapObjectAssumeStrong();
          Tagged<WeakFixedArray> extra_array =
              WeakFixedArray::cast(extra_object);
          return extra_array->length() > 2 ? InlineCacheState::POLYMORPHIC
                                           : InlineCacheState::MONOMORPHIC;
        }
      }
      // TODO(1393773): Remove once the issue is solved.
      Address vector_ptr = vector().ptr();
      config_.isolate()->PushParamsAndDie(
          reinterpret_cast<void*>(feedback.ptr()),
          reinterpret_cast<void*>(extra.ptr()),
          reinterpret_cast<void*>(vector_ptr),
          reinterpret_cast<void*>(static_cast<intptr_t>(slot_.ToInt())),
          reinterpret_cast<void*>(static_cast<intptr_t>(kind())),
          // Include part of the feedback vector containing the slot.
          reinterpret_cast<void*>(
              vector_ptr + FeedbackVector::OffsetOfElementAt(slot_.ToInt())));
      UNREACHABLE();
    }
    case FeedbackSlotKind::kCall: {
      Tagged<HeapObject> heap_object;
      if (feedback == MegamorphicSentinel()) {
        return InlineCacheState::GENERIC;
      } else if (feedback->IsWeakOrCleared()) {
        if (feedback.GetHeapObjectIfWeak(&heap_object)) {
          if (IsFeedbackCell(heap_object)) {
            return InlineCacheState::POLYMORPHIC;
          }
          CHECK(IsJSFunction(heap_object) || IsJSBoundFunction(heap_object));
        }
        return InlineCacheState::MONOMORPHIC;
      } else if (feedback.GetHeapObjectIfStrong(&heap_object) &&
                 IsAllocationSite(heap_object)) {
        return InlineCacheState::MONOMORPHIC;
      }

      CHECK_EQ(feedback, UninitializedSentinel());
      return InlineCacheState::UNINITIALIZED;
    }
    case FeedbackSlotKind::kBinaryOp: {
      BinaryOperationHint hint = GetBinaryOperationFeedback();
      if (hint == BinaryOperationHint::kNone) {
        return InlineCacheState::UNINITIALIZED;
      } else if (hint == BinaryOperationHint::kAny) {
        return InlineCacheState::GENERIC;
      }

      return InlineCacheState::MONOMORPHIC;
    }
    case FeedbackSlotKind::kCompareOp: {
      CompareOperationHint hint = GetCompareOperationFeedback();
      if (hint == CompareOperationHint::kNone) {
        return InlineCacheState::UNINITIALIZED;
      } else if (hint == CompareOperationHint::kAny) {
        return InlineCacheState::GENERIC;
      }

      return InlineCacheState::MONOMORPHIC;
    }
    case FeedbackSlotKind::kForIn: {
      ForInHint hint = GetForInFeedback();
      if (hint == ForInHint::kNone) {
        return InlineCacheState::UNINITIALIZED;
      } else if (hint == ForInHint::kAny) {
        return InlineCacheState::GENERIC;
      }
      return InlineCacheState::MONOMORPHIC;
    }
    case FeedbackSlotKind::kInstanceOf: {
      if (feedback == UninitializedSentinel()) {
        return InlineCacheState::UNINITIALIZED;
      } else if (feedback == MegamorphicSentinel()) {
        return InlineCacheState::MEGAMORPHIC;
      }
      return InlineCacheState::MONOMORPHIC;
    }
    case FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral: {
      if (feedback == UninitializedSentinel()) {
        return InlineCacheState::UNINITIALIZED;
      } else if (feedback->IsWeakOrCleared()) {
        // Don't check if the map is cleared.
        return InlineCacheState::MONOMORPHIC;
      }

      return InlineCacheState::MEGAMORPHIC;
    }

    case FeedbackSlotKind::kCloneObject: {
      if (feedback == UninitializedSentinel()) {
        return InlineCacheState::UNINITIALIZED;
      }
      if (feedback == MegamorphicSentinel()) {
        return InlineCacheState::MEGAMORPHIC;
      }
      if (feedback->IsWeakOrCleared()) {
        return InlineCacheState::MONOMORPHIC;
      }

      DCHECK(IsWeakFixedArray(feedback.GetHeapObjectAssumeStrong()));
      return InlineCacheState::POLYMORPHIC;
    }

    case FeedbackSlotKind::kInvalid:
      UNREACHABLE();
  }
  return InlineCacheState::UNINITIALIZED;
}

void FeedbackNexus::ConfigurePropertyCellMode(Handle<PropertyCell> cell) {
  DCHECK(IsGlobalICKind(kind()));
  SetFeedback(HeapObjectReference::Weak(*cell), UPDATE_WRITE_BARRIER,
              UninitializedSentinel(), SKIP_WRITE_BARRIER);
}

bool FeedbackNexus::ConfigureLexicalVarMode(int script_context_index,
                                            int context_slot_index,
                                            bool immutable) {
  DCHECK(IsGlobalICKind(kind()));
  DCHECK_LE(0, script_context_index);
  DCHECK_LE(0, context_slot_index);
  if (!ContextIndexBits::is_valid(script_context_index) ||
      !SlotIndexBits::is_valid(context_slot_index) ||
      !ImmutabilityBit::is_valid(immutable)) {
    return false;
  }
  int config = ContextIndexBits::encode(script_context_index) |
               SlotIndexBits::encode(context_slot_index) |
               ImmutabilityBit::encode(immutable);

  SetFeedback(Smi::From31BitPattern(config), SKIP_WRITE_BARRIER,
              UninitializedSentinel(), SKIP_WRITE_BARRIER);
  return true;
}

void FeedbackNexus::ConfigureHandlerMode(const MaybeObjectHandle& handler) {
  DCHECK(IsGlobalICKind(kind()));
  DCHECK(IC::IsHandler(*handler));
  SetFeedback(HeapObjectReference::ClearedValue(GetIsolate()),
              UPDATE_WRITE_BARRIER, *handler, UPDATE_WRITE_BARRIER);
}

void FeedbackNexus::ConfigureCloneObject(
    Handle<Map> source_map, const MaybeObjectHandle& handler_handle) {
  // TODO(olivf): Introduce a CloneHandler to deal with all the logic of this
  // state machine which is now spread between Runtime_CloneObjectIC_Miss and
  // this method.
  auto GetHandler = [=]() {
    if (handler_handle->IsSmi()) {
      return *handler_handle;
    }
    return HeapObjectReference::MakeWeak(*handler_handle);
  };
  DCHECK(config()->can_write());
  Isolate* isolate = GetIsolate();
  Handle<HeapObject> feedback;
  {
    MaybeObject maybe_feedback = GetFeedback();
    if (maybe_feedback->IsStrongOrWeak()) {
      feedback = handle(maybe_feedback.GetHeapObject(), isolate);
    } else {
      DCHECK(maybe_feedback->IsCleared());
    }
  }
  switch (ic_state()) {
    case InlineCacheState::UNINITIALIZED:
      // Cache the first map seen which meets the fast case requirements.
      SetFeedback(HeapObjectReference::Weak(*source_map), UPDATE_WRITE_BARRIER,
                  GetHandler());
      break;
    case InlineCacheState::MONOMORPHIC:
      if (feedback.is_null() || feedback.is_identical_to(source_map) ||
          Map::cast(*feedback)->is_deprecated()) {
        SetFeedback(HeapObjectReference::Weak(*source_map),
                    UPDATE_WRITE_BARRIER, GetHandler());
      } else {
        // Transition to POLYMORPHIC.
        Handle<WeakFixedArray> array =
            CreateArrayOfSize(2 * kCloneObjectPolymorphicEntrySize);
        DisallowGarbageCollection no_gc;
        Tagged<WeakFixedArray> raw_array = *array;
        raw_array->set(0, HeapObjectReference::Weak(*feedback));
        raw_array->set(1, GetFeedbackExtra());
        raw_array->set(2, HeapObjectReference::Weak(*source_map));
        raw_array->set(3, GetHandler());
        SetFeedback(raw_array, UPDATE_WRITE_BARRIER,
                    HeapObjectReference::ClearedValue(isolate));
      }
      break;
    case InlineCacheState::POLYMORPHIC: {
      const int kMaxElements = v8_flags.max_valid_polymorphic_map_count *
                               kCloneObjectPolymorphicEntrySize;
      Handle<WeakFixedArray> array = Handle<WeakFixedArray>::cast(feedback);
      int i = 0;
      for (; i < array->length(); i += kCloneObjectPolymorphicEntrySize) {
        MaybeObject feedback_map = array->get(i);
        if (feedback_map->IsCleared()) break;
        Handle<Map> cached_map(Map::cast(feedback_map.GetHeapObject()),
                               isolate);
        if (cached_map.is_identical_to(source_map) ||
            cached_map->is_deprecated())
          break;
      }

      if (i >= array->length()) {
        if (i == kMaxElements) {
          // Transition to MEGAMORPHIC.
          MaybeObject sentinel = MegamorphicSentinel();
          SetFeedback(sentinel, SKIP_WRITE_BARRIER,
                      HeapObjectReference::ClearedValue(isolate));
          break;
        }

        // Grow polymorphic feedback array.
        Handle<WeakFixedArray> new_array = CreateArrayOfSize(
            array->length() + kCloneObjectPolymorphicEntrySize);
        for (int j = 0; j < array->length(); ++j) {
          new_array->set(j, array->get(j));
        }
        SetFeedback(*new_array);
        array = new_array;
      }

      array->set(i, HeapObjectReference::Weak(*source_map));
      array->set(i + 1, GetHandler());
      break;
    }

    default:
      UNREACHABLE();
  }
}

int FeedbackNexus::GetCallCount() {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = GetFeedbackExtra()->cast<Object>();
  CHECK(IsSmi(call_count));
  uint32_t value = static_cast<uint32_t>(Smi::ToInt(call_count));
  return CallCountField::decode(value);
}

void FeedbackNexus::SetSpeculationMode(SpeculationMode mode) {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = GetFeedbackExtra()->cast<Object>();
  CHECK(IsSmi(call_count));
  uint32_t count = static_cast<uint32_t>(Smi::ToInt(call_count));
  count = SpeculationModeField::update(count, mode);
  MaybeObject feedback = GetFeedback();
  // We could've skipped WB here (since we set the slot to the same value again)
  // but we don't to make WB verification happy.
  SetFeedback(feedback, UPDATE_WRITE_BARRIER, Smi::FromInt(count),
              SKIP_WRITE_BARRIER);
}

SpeculationMode FeedbackNexus::GetSpeculationMode() {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = GetFeedbackExtra()->cast<Object>();
  CHECK(IsSmi(call_count));
  uint32_t value = static_cast<uint32_t>(Smi::ToInt(call_count));
  return SpeculationModeField::decode(value);
}

CallFeedbackContent FeedbackNexus::GetCallFeedbackContent() {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = GetFeedbackExtra()->cast<Object>();
  CHECK(IsSmi(call_count));
  uint32_t value = static_cast<uint32_t>(Smi::ToInt(call_count));
  return CallFeedbackContentField::decode(value);
}

float FeedbackNexus::ComputeCallFrequency() {
  DCHECK(IsCallICKind(kind()));

  double const invocation_count = vector()->invocation_count(kRelaxedLoad);
  double const call_count = GetCallCount();
  if (invocation_count == 0.0) {  // Prevent division by 0.
    return 0.0f;
  }
  return static_cast<float>(call_count / invocation_count);
}

void FeedbackNexus::ConfigureMonomorphic(Handle<Name> name,
                                         Handle<Map> receiver_map,
                                         const MaybeObjectHandle& handler) {
  DCHECK(handler.is_null() || IC::IsHandler(*handler));
  if (kind() == FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral) {
    SetFeedback(HeapObjectReference::Weak(*receiver_map), UPDATE_WRITE_BARRIER,
                *name);
  } else {
    if (name.is_null()) {
      SetFeedback(HeapObjectReference::Weak(*receiver_map),
                  UPDATE_WRITE_BARRIER, *handler);
    } else {
      Handle<WeakFixedArray> array = CreateArrayOfSize(2);
      array->set(0, HeapObjectReference::Weak(*receiver_map));
      array->set(1, *handler);
      SetFeedback(*name, UPDATE_WRITE_BARRIER, *array);
    }
  }
}

void FeedbackNexus::ConfigurePolymorphic(
    Handle<Name> name, std::vector<MapAndHandler> const& maps_and_handlers) {
  int receiver_count = static_cast<int>(maps_and_handlers.size());
  DCHECK_GT(receiver_count, 1);
  Handle<WeakFixedArray> array = CreateArrayOfSize(receiver_count * 2);

  for (int current = 0; current < receiver_count; ++current) {
    Handle<Map> map = maps_and_handlers[current].first;
    array->set(current * 2, HeapObjectReference::Weak(*map));
    MaybeObjectHandle handler = maps_and_handlers[current].second;
    DCHECK(IC::IsHandler(*handler));
    array->set(current * 2 + 1, *handler);
  }

  if (name.is_null()) {
    SetFeedback(*array, UPDATE_WRITE_BARRIER, UninitializedSentinel(),
                SKIP_WRITE_BARRIER);
  } else {
    SetFeedback(*name, UPDATE_WRITE_BARRIER, *array);
  }
}

int FeedbackNexus::ExtractMaps(MapHandles* maps) const {
  DisallowGarbageCollection no_gc;
  int found = 0;
  for (FeedbackIterator it(this); !it.done(); it.Advance()) {
    maps->push_back(config()->NewHandle(it.map()));
    found++;
  }

  return found;
}

int FeedbackNexus::ExtractMapsAndFeedback(
    std::vector<MapAndFeedback>* maps_and_feedback) const {
  DisallowGarbageCollection no_gc;
  int found = 0;

  for (FeedbackIterator it(this); !it.done(); it.Advance()) {
    Handle<Map> map = config()->NewHandle(it.map());
    MaybeObject maybe_handler = it.handler();
    if (!maybe_handler->IsCleared()) {
      DCHECK(IC::IsHandler(maybe_handler) ||
             IsDefineKeyedOwnPropertyInLiteralKind(kind()));
      MaybeObjectHandle handler = config()->NewHandle(maybe_handler);
      maps_and_feedback->push_back(MapAndHandler(map, handler));
      found++;
    }
  }

  return found;
}

MaybeObjectHandle FeedbackNexus::ExtractMegaDOMHandler() {
  DCHECK(ic_state() == InlineCacheState::MEGADOM);
  DisallowGarbageCollection no_gc;

  auto pair = GetFeedbackPair();
  MaybeObject maybe_handler = pair.second;
  if (!maybe_handler->IsCleared()) {
    MaybeObjectHandle handler = config()->NewHandle(maybe_handler);
    return handler;
  }

  return MaybeObjectHandle();
}

int FeedbackNexus::ExtractMapsAndHandlers(
    std::vector<MapAndHandler>* maps_and_handlers,
    TryUpdateHandler map_handler) const {
  DCHECK(!IsDefineKeyedOwnPropertyInLiteralKind(kind()));
  DisallowGarbageCollection no_gc;
  int found = 0;

  for (FeedbackIterator it(this); !it.done(); it.Advance()) {
    Handle<Map> map = config()->NewHandle(it.map());
    MaybeObject maybe_handler = it.handler();
    if (!maybe_handler->IsCleared()) {
      DCHECK(IC::IsHandler(maybe_handler));
      MaybeObjectHandle handler = config()->NewHandle(maybe_handler);
      if (map_handler && !(map_handler(map).ToHandle(&map))) {
        continue;
      }
      maps_and_handlers->push_back(MapAndHandler(map, handler));
      found++;
    }
  }

  return found;
}

MaybeObjectHandle FeedbackNexus::FindHandlerForMap(Handle<Map> map) const {
  DCHECK(!IsStoreInArrayLiteralICKind(kind()));

  for (FeedbackIterator it(this); !it.done(); it.Advance()) {
    if (it.map() == *map && !it.handler()->IsCleared()) {
      return config()->NewHandle(it.handler());
    }
  }
  return MaybeObjectHandle();
}

Tagged<Name> FeedbackNexus::GetName() const {
  if (IsKeyedStoreICKind(kind()) || IsKeyedLoadICKind(kind()) ||
      IsKeyedHasICKind(kind()) || IsDefineKeyedOwnICKind(kind())) {
    MaybeObject feedback = GetFeedback();
    if (IsPropertyNameFeedback(feedback)) {
      return Name::cast(feedback.GetHeapObjectAssumeStrong());
    }
  }
  if (IsDefineKeyedOwnPropertyInLiteralKind(kind())) {
    MaybeObject extra = GetFeedbackExtra();
    if (IsPropertyNameFeedback(extra)) {
      return Name::cast(extra.GetHeapObjectAssumeStrong());
    }
  }
  return {};
}

KeyedAccessLoadMode FeedbackNexus::GetKeyedAccessLoadMode() const {
  DCHECK(IsKeyedLoadICKind(kind()) || IsKeyedHasICKind(kind()));
  // TODO(victorgomes): The KeyedAccessLoadMode::kInBounds is doing double duty
  // here. It shouldn't be used for property loads.
  if (GetKeyType() == IcCheckType::kProperty) {
    return KeyedAccessLoadMode::kInBounds;
  }
  std::vector<MapAndHandler> maps_and_handlers;
  ExtractMapsAndHandlers(&maps_and_handlers);
  KeyedAccessLoadMode mode = KeyedAccessLoadMode::kInBounds;
  for (MapAndHandler map_and_handler : maps_and_handlers) {
    mode = GeneralizeKeyedAccessLoadMode(
        mode, LoadHandler::GetKeyedAccessLoadMode(*map_and_handler.second));
  }
  return mode;
}

namespace {

bool BuiltinHasKeyedAccessStoreMode(Builtin builtin) {
  DCHECK(Builtins::IsBuiltinId(builtin));
  switch (builtin) {
    case Builtin::kKeyedStoreIC_SloppyArguments_InBounds:
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionGrowAndHandleCOW:
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionIgnoreTypedArrayOOB:
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionHandleCOW:
    case Builtin::kStoreFastElementIC_InBounds:
    case Builtin::kStoreFastElementIC_NoTransitionGrowAndHandleCOW:
    case Builtin::kStoreFastElementIC_NoTransitionIgnoreTypedArrayOOB:
    case Builtin::kStoreFastElementIC_NoTransitionHandleCOW:
    case Builtin::kElementsTransitionAndStore_InBounds:
    case Builtin::kElementsTransitionAndStore_NoTransitionGrowAndHandleCOW:
    case Builtin::kElementsTransitionAndStore_NoTransitionIgnoreTypedArrayOOB:
    case Builtin::kElementsTransitionAndStore_NoTransitionHandleCOW:
      return true;
    default:
      return false;
  }
  UNREACHABLE();
}

KeyedAccessStoreMode KeyedAccessStoreModeForBuiltin(Builtin builtin) {
  DCHECK(BuiltinHasKeyedAccessStoreMode(builtin));
  switch (builtin) {
    case Builtin::kKeyedStoreIC_SloppyArguments_InBounds:
    case Builtin::kStoreFastElementIC_InBounds:
    case Builtin::kElementsTransitionAndStore_InBounds:
      return KeyedAccessStoreMode::kInBounds;
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionGrowAndHandleCOW:
    case Builtin::kStoreFastElementIC_NoTransitionGrowAndHandleCOW:
    case Builtin::kElementsTransitionAndStore_NoTransitionGrowAndHandleCOW:
      return KeyedAccessStoreMode::kGrowAndHandleCOW;
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionIgnoreTypedArrayOOB:
    case Builtin::kStoreFastElementIC_NoTransitionIgnoreTypedArrayOOB:
    case Builtin::kElementsTransitionAndStore_NoTransitionIgnoreTypedArrayOOB:
      return KeyedAccessStoreMode::kIgnoreTypedArrayOOB;
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionHandleCOW:
    case Builtin::kStoreFastElementIC_NoTransitionHandleCOW:
    case Builtin::kElementsTransitionAndStore_NoTransitionHandleCOW:
      return KeyedAccessStoreMode::kHandleCOW;
    default:
      UNREACHABLE();
  }
}

}  // namespace

KeyedAccessStoreMode FeedbackNexus::GetKeyedAccessStoreMode() const {
  DCHECK(IsKeyedStoreICKind(kind()) || IsStoreInArrayLiteralICKind(kind()) ||
         IsDefineKeyedOwnPropertyInLiteralKind(kind()) ||
         IsDefineKeyedOwnICKind(kind()));
  KeyedAccessStoreMode mode = KeyedAccessStoreMode::kInBounds;

  if (GetKeyType() == IcCheckType::kProperty) return mode;

  std::vector<MapAndHandler> maps_and_handlers;
  ExtractMapsAndHandlers(&maps_and_handlers);
  for (const MapAndHandler& map_and_handler : maps_and_handlers) {
    const MaybeObjectHandle maybe_code_handler = map_and_handler.second;
    // The first handler that isn't the slow handler will have the bits we need.
    Builtin builtin_handler = Builtin::kNoBuiltinId;
    if (IsStoreHandler(*maybe_code_handler.object())) {
      Handle<StoreHandler> data_handler =
          Handle<StoreHandler>::cast(maybe_code_handler.object());

      if (IsSmi(data_handler->smi_handler())) {
        // Decode the KeyedAccessStoreMode information from the Handler.
        mode = StoreHandler::GetKeyedAccessStoreMode(
            MaybeObject::FromObject(data_handler->smi_handler()));
        if (!StoreModeIsInBounds(mode)) return mode;
        continue;
      } else {
        Tagged<Code> code = Code::cast(data_handler->smi_handler());
        builtin_handler = code->builtin_id();
      }

    } else if (IsSmi(*maybe_code_handler.object())) {
      // Skip for Proxy Handlers.
      if (*maybe_code_handler.object() == StoreHandler::StoreProxy()) {
        continue;
      }
      // Decode the KeyedAccessStoreMode information from the Handler.
      mode = StoreHandler::GetKeyedAccessStoreMode(*maybe_code_handler);
      if (!StoreModeIsInBounds(mode)) return mode;
      continue;
    } else if (IsDefineKeyedOwnICKind(kind())) {
      mode = StoreHandler::GetKeyedAccessStoreMode(*maybe_code_handler);
      if (!StoreModeIsInBounds(mode)) return mode;
      continue;
    } else {
      // Element store without prototype chain check.
      Tagged<Code> code = Code::cast(*maybe_code_handler.object());
      builtin_handler = code->builtin_id();
    }

    if (Builtins::IsBuiltinId(builtin_handler)) {
      if (!BuiltinHasKeyedAccessStoreMode(builtin_handler)) continue;

      mode = KeyedAccessStoreModeForBuiltin(builtin_handler);
      break;
    }
  }

  return mode;
}

IcCheckType FeedbackNexus::GetKeyType() const {
  DCHECK(IsKeyedStoreICKind(kind()) || IsKeyedLoadICKind(kind()) ||
         IsStoreInArrayLiteralICKind(kind()) || IsKeyedHasICKind(kind()) ||
         IsDefineKeyedOwnPropertyInLiteralKind(kind()) ||
         IsDefineKeyedOwnICKind(kind()));
  auto pair = GetFeedbackPair();
  MaybeObject feedback = pair.first;
  if (feedback == MegamorphicSentinel()) {
    return static_cast<IcCheckType>(
        Smi::ToInt(pair.second->template cast<Object>()));
  }
  MaybeObject maybe_name = IsDefineKeyedOwnPropertyInLiteralKind(kind()) ||
                                   IsDefineKeyedOwnICKind(kind())
                               ? pair.second
                               : feedback;
  return IsPropertyNameFeedback(maybe_name) ? IcCheckType::kProperty
                                            : IcCheckType::kElement;
}

BinaryOperationHint FeedbackNexus::GetBinaryOperationFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kBinaryOp);
  int feedback = GetFeedback().ToSmi().value();
  return BinaryOperationHintFromFeedback(feedback);
}

CompareOperationHint FeedbackNexus::GetCompareOperationFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kCompareOp);
  int feedback = GetFeedback().ToSmi().value();
  return CompareOperationHintFromFeedback(feedback);
}

ForInHint FeedbackNexus::GetForInFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kForIn);
  int feedback = GetFeedback().ToSmi().value();
  return ForInHintFromFeedback(static_cast<ForInFeedback>(feedback));
}

MaybeHandle<JSObject> FeedbackNexus::GetConstructorFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kInstanceOf);
  MaybeObject feedback = GetFeedback();
  Tagged<HeapObject> heap_object;
  if (feedback.GetHeapObjectIfWeak(&heap_object)) {
    return config()->NewHandle(JSObject::cast(heap_object));
  }
  return MaybeHandle<JSObject>();
}

FeedbackIterator::FeedbackIterator(const FeedbackNexus* nexus)
    : done_(false), index_(-1), state_(kOther) {
  DCHECK(
      IsLoadICKind(nexus->kind()) || IsSetNamedICKind(nexus->kind()) ||
      IsKeyedLoadICKind(nexus->kind()) || IsKeyedStoreICKind(nexus->kind()) ||
      IsDefineNamedOwnICKind(nexus->kind()) ||
      IsDefineKeyedOwnPropertyInLiteralKind(nexus->kind()) ||
      IsStoreInArrayLiteralICKind(nexus->kind()) ||
      IsKeyedHasICKind(nexus->kind()) || IsDefineKeyedOwnICKind(nexus->kind()));

  DisallowGarbageCollection no_gc;
  auto pair = nexus->GetFeedbackPair();
  MaybeObject feedback = pair.first;
  bool is_named_feedback = IsPropertyNameFeedback(feedback);
  Tagged<HeapObject> heap_object;

  if ((feedback.GetHeapObjectIfStrong(&heap_object) &&
       IsWeakFixedArray(heap_object)) ||
      is_named_feedback) {
    index_ = 0;
    state_ = kPolymorphic;
    heap_object = feedback.GetHeapObjectAssumeStrong();
    if (is_named_feedback) {
      polymorphic_feedback_ = nexus->config()->NewHandle(
          WeakFixedArray::cast(pair.second.GetHeapObjectAssumeStrong()));
    } else {
      polymorphic_feedback_ =
          nexus->config()->NewHandle(WeakFixedArray::cast(heap_object));
    }
    AdvancePolymorphic();
  } else if (feedback.GetHeapObjectIfWeak(&heap_object)) {
    state_ = kMonomorphic;
    MaybeObject handler = pair.second;
    map_ = Map::cast(heap_object);
    handler_ = handler;
  } else {
    done_ = true;
  }
}

void FeedbackIterator::Advance() {
  CHECK(!done_);

  if (state_ == kMonomorphic) {
    done_ = true;
    return;
  }

  CHECK_EQ(state_, kPolymorphic);
  AdvancePolymorphic();
}

void FeedbackIterator::AdvancePolymorphic() {
  CHECK(!done_);
  CHECK_EQ(state_, kPolymorphic);
  int length = polymorphic_feedback_->length();
  Tagged<HeapObject> heap_object;

  while (index_ < length) {
    if (polymorphic_feedback_->get(index_).GetHeapObjectIfWeak(&heap_object)) {
      MaybeObject handler = polymorphic_feedback_->get(index_ + kHandlerOffset);
      map_ = Map::cast(heap_object);
      handler_ = handler;
      index_ += kEntrySize;
      return;
    }
    index_ += kEntrySize;
  }

  CHECK_EQ(index_, length);
  done_ = true;
}
}  // namespace internal
}  // namespace v8
