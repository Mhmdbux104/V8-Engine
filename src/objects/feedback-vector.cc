// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/feedback-vector.h"

#include <bit>
#include <optional>

#include "src/base/platform/mutex.h"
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
#include "src/objects/literal-objects-inl.h"
#include "src/objects/map-inl.h"
#include "src/objects/objects.h"

namespace v8::internal {

FeedbackSlot FeedbackVectorSpec::AddSlot(FeedbackSlotKind kind) {
  int slot = slot_count();
  int entries_per_slot = FeedbackMetadata::GetSlotSize(kind);
  append(kind);
  for (int i = 1; i < entries_per_slot; i++) {
    append(FeedbackSlotKind::kInvalid);
  }
  return FeedbackSlot(slot);
}

static bool IsPropertyNameFeedback(Tagged<MaybeObject> feedback) {
  Tagged<HeapObject> heap_object;
  if (!feedback.GetHeapObjectIfStrong(&heap_object)) return false;
  if (IsString(heap_object)) {
    DCHECK(IsInternalizedString(heap_object));
    return true;
  }
  if (!IsSymbol(heap_object)) return false;
  Tagged<Symbol> symbol = Cast<Symbol>(heap_object);
  ReadOnlyRoots roots = GetReadOnlyRoots();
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

uint16_t FeedbackMetadata::GetCreateClosureParameterCount(int index) const {
  DCHECK_LT(index, create_closure_slot_count());
  int offset = kHeaderSize + word_count() * kInt32Size + index * kUInt16Size;
  return ReadField<uint16_t>(offset);
}

void FeedbackMetadata::SetCreateClosureParameterCount(
    int index, uint16_t parameter_count) {
  DCHECK_LT(index, create_closure_slot_count());
  int offset = kHeaderSize + word_count() * kInt32Size + index * kUInt16Size;
  return WriteField<uint16_t>(offset, parameter_count);
}

// static
template <typename IsolateT>
Handle<FeedbackMetadata> FeedbackMetadata::New(IsolateT* isolate,
                                               const FeedbackVectorSpec* spec) {
  auto* factory = isolate->factory();

  const int slot_count = spec->slot_count();
  const int create_closure_slot_count = spec->create_closure_slot_count();
  if (slot_count == 0 && create_closure_slot_count == 0) {
    return factory->empty_feedback_metadata();
  }
#ifdef DEBUG
  for (int i = 0; i < slot_count;) {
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
    FeedbackSlot slot(i);
    FeedbackSlotKind kind = spec->GetKind(slot);
    metadata->SetKind(slot, kind);
  }

  for (int i = 0; i < create_closure_slot_count; i++) {
    uint16_t parameter_count = spec->GetCreateClosureParameterCount(i);
    metadata->SetCreateClosureParameterCount(i, parameter_count);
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
    case FeedbackSlotKind::kTypeOf:
      return "TypeOf";
    case FeedbackSlotKind::kCloneObject:
      return "CloneObject";
    case FeedbackSlotKind::kJumpLoop:
      return "JumpLoop";
    case FeedbackSlotKind::kStringAddAndInternalize:
      return "StringAddAndInternalize";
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
DirectHandle<ClosureFeedbackCellArray> ClosureFeedbackCellArray::New(
    Isolate* isolate, DirectHandle<SharedFunctionInfo> shared,
    AllocationType allocation) {
  int length = shared->feedback_metadata()->create_closure_slot_count();
  if (length == 0) {
    return isolate->factory()->empty_closure_feedback_cell_array();
  }

  // Pre-allocate the cells s.t. we can initialize `result` without further
  // allocation.
  DirectHandleVector<FeedbackCell> cells(isolate);
  cells.reserve(length);
  for (int i = 0; i < length; i++) {
    DirectHandle<FeedbackCell> cell = isolate->factory()->NewNoClosuresCell();
#ifdef V8_ENABLE_LEAPTIERING
    uint16_t parameter_count =
        shared->feedback_metadata()->GetCreateClosureParameterCount(i);
    auto initial_code = BUILTIN_CODE(isolate, CompileLazy);
    FeedbackCell::AllocateAndInstallJSDispatchHandle(
        cell, FeedbackCell::kDispatchHandleOffset, isolate, parameter_count,
        initial_code);
#endif
    cells.push_back(cell);
  }

  std::optional<DisallowGarbageCollection> no_gc;
  auto result = Allocate(isolate, length, &no_gc, allocation);
  for (int i = 0; i < length; i++) {
    result->set(i, *cells[i]);
  }

  return result;
}

// static
Handle<FeedbackVector> FeedbackVector::New(
    Isolate* isolate, DirectHandle<SharedFunctionInfo> shared,
    DirectHandle<ClosureFeedbackCellArray> closure_feedback_cell_array,
    DirectHandle<FeedbackCell> parent_feedback_cell,
    IsCompiledScope* is_compiled_scope) {
  DCHECK(is_compiled_scope->is_compiled());
  Factory* factory = isolate->factory();

  DirectHandle<FeedbackMetadata> feedback_metadata(shared->feedback_metadata(),
                                                   isolate);
  const int slot_count = feedback_metadata->slot_count();

  Handle<FeedbackVector> vector = factory->NewFeedbackVector(
      shared, closure_feedback_cell_array, parent_feedback_cell);

  DCHECK_EQ(vector->length(), slot_count);

  DCHECK_EQ(vector->shared_function_info(), *shared);
  DCHECK_EQ(vector->invocation_count(), 0);
#ifndef V8_ENABLE_LEAPTIERING
  DCHECK_EQ(vector->tiering_state(), TieringState::kNone);
  DCHECK(!vector->maybe_has_maglev_code());
  DCHECK(!vector->maybe_has_turbofan_code());
  DCHECK(vector->maybe_optimized_code().IsCleared());
#endif  // !V8_ENABLE_LEAPTIERING

  // Ensure we can skip the write barrier
  DirectHandle<Symbol> uninitialized_sentinel = UninitializedSentinel(isolate);
  DCHECK_EQ(ReadOnlyRoots(isolate).uninitialized_symbol(),
            *uninitialized_sentinel);
  for (int i = 0; i < slot_count;) {
    FeedbackSlot slot(i);
    FeedbackSlotKind kind = feedback_metadata->GetKind(slot);
    int entry_size = FeedbackMetadata::GetSlotSize(kind);

    Tagged<MaybeObject> extra_value = *uninitialized_sentinel;
    switch (kind) {
      case FeedbackSlotKind::kLoadGlobalInsideTypeof:
      case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
      case FeedbackSlotKind::kStoreGlobalSloppy:
      case FeedbackSlotKind::kStoreGlobalStrict:
      case FeedbackSlotKind::kJumpLoop:
        vector->Set(slot, ClearedValue(isolate), SKIP_WRITE_BARRIER);
        break;
      case FeedbackSlotKind::kForIn:
      case FeedbackSlotKind::kCompareOp:
      case FeedbackSlotKind::kBinaryOp:
      case FeedbackSlotKind::kTypeOf:
        vector->Set(slot, Smi::zero(), SKIP_WRITE_BARRIER);
        break;
      case FeedbackSlotKind::kLiteral:
        vector->Set(slot, Smi::zero(), SKIP_WRITE_BARRIER);
        break;
      case FeedbackSlotKind::kCall:
        vector->Set(slot, *uninitialized_sentinel, SKIP_WRITE_BARRIER);
        extra_value = Smi::zero();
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
      case FeedbackSlotKind::kStringAddAndInternalize:
        vector->Set(slot, Smi::zero(), SKIP_WRITE_BARRIER);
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
  DirectHandle<FeedbackMetadata> metadata =
      FeedbackMetadata::New(isolate, spec);
  DirectHandle<SharedFunctionInfo> shared =
      isolate->factory()->NewSharedFunctionInfoForBuiltin(
          isolate->factory()->empty_string(), Builtin::kIllegal, 0, kDontAdapt);
  // Set the raw feedback metadata to circumvent checks that we are not
  // overwriting existing metadata.
  shared->set_raw_outer_scope_info_or_feedback_metadata(*metadata);
  DirectHandle<ClosureFeedbackCellArray> closure_feedback_cell_array =
      ClosureFeedbackCellArray::New(isolate, shared);
  DirectHandle<FeedbackCell> parent_cell =
      isolate->factory()->NewNoClosuresCell();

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
    Isolate* isolate, DirectHandle<FeedbackVector> vector) {
  DCHECK(!isolate->is_best_effort_code_coverage());
  if (!vector->shared_function_info()->IsSubjectToDebugging()) return;
  DirectHandle<ArrayList> list = Cast<ArrayList>(
      isolate->factory()->feedback_vectors_for_profiling_tools());
  list = ArrayList::Add(isolate, list, vector);
  isolate->SetFeedbackVectorsForProfilingTools(*list);
}

#ifdef V8_ENABLE_LEAPTIERING

void FeedbackVector::set_tiering_in_progress(bool in_progress) {
  set_flags(TieringInProgressBit::update(flags(), in_progress));
}

#else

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
  set_maybe_optimized_code(MakeWeak(code->wrapper()));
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
  set_maybe_optimized_code(ClearedValue(GetIsolate()));
  set_maybe_has_maglev_code(false);
  set_maybe_has_turbofan_code(false);
}

void FeedbackVector::EvictOptimizedCodeMarkedForDeoptimization(
    Isolate* isolate, Tagged<SharedFunctionInfo> shared, const char* reason) {
  Tagged<MaybeObject> slot = maybe_optimized_code();
  if (slot.IsCleared()) {
    set_maybe_has_maglev_code(false);
    set_maybe_has_turbofan_code(false);
    return;
  }

  Tagged<Code> code = Cast<CodeWrapper>(slot.GetHeapObject())->code(isolate);
  if (code->marked_for_deoptimization()) {
    Deoptimizer::TraceEvictFromOptimizedCodeCache(isolate, shared, reason);
    ClearOptimizedCode();
  }
}

void FeedbackVector::set_tiering_state(TieringState state) {
  int32_t new_flags = flags();
  new_flags = TieringStateBits::update(new_flags, state);
  set_flags(new_flags);
}

#endif  // V8_ENABLE_LEAPTIERING

void FeedbackVector::set_smi_elements_to_non_smi_elements_state(
    SmiElementsToNonSmiElementsState state) {
  int32_t new_flags = flags();
  new_flags = SmiElementsToNonSmiElementsStateBits::update(new_flags, state);
  set_flags(new_flags);
}

void FeedbackVector::reset_flags() {
  set_flags(
#ifdef V8_ENABLE_LEAPTIERING
      TieringInProgressBit::encode(false) |
#else
      TieringStateBits::encode(TieringState::kNone) |
      LogNextExecutionBit::encode(false) |
      MaybeHasMaglevCodeBit::encode(false) |
      MaybeHasTurbofanCodeBit::encode(false) |
#endif  // V8_ENABLE_LEAPTIERING
      OsrTieringInProgressBit::encode(false) |
      MaybeHasMaglevOsrCodeBit::encode(false) |
      MaybeHasTurbofanOsrCodeBit::encode(false));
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
  if (*buffer_index + 1 > *buffer_length) {
    Extend(buffer, buffer_index, buffer_length);
  }
  (*buffer)[(*buffer_index)++] = data;
}

void AppendString(uint32_t** buffer, int* buffer_index, int* buffer_length,
                  Tagged<String> str) {
  while (*buffer_index + str->length() / 4 + 2 >
         static_cast<uint32_t>(*buffer_length)) {
    Extend(buffer, buffer_index, buffer_length);
  }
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

Tagged<JSFunction> FunctionInNativeContext(Isolate* isolate,
                                           Tagged<JSObject> holder, int index,
                                           bool get_of_accessor_pair = false) {
  if (holder->map()->is_dictionary_map() ||
      index >= holder->map()->NumberOfOwnDescriptors()) {
    return JSFunction();
  }
  Tagged<DescriptorArray> descs = holder->map()->instance_descriptors(isolate);
  if (get_of_accessor_pair) {
    Tagged<Object> object = descs->GetStrongValue(InternalIndex(index));
    DCHECK(IsAccessorPair(object));
    Tagged<AccessorPair> accessor = Cast<AccessorPair>(object);
    DCHECK(IsJSFunction(accessor->getter()));
    return Cast<JSFunction>(accessor->getter());
  }
  PropertyDetails details = descs->GetDetails(InternalIndex(index));
  FieldIndex field_index = FieldIndex::ForDetails(holder->map(), details);
  return Cast<JSFunction>(holder->RawFastPropertyAt(field_index));
}

Tagged<JSFunction> GlobalFunction(Isolate* isolate, Tagged<JSFunction> function,
                                  const char* name) {
  Handle<String> str = isolate->factory()->InternalizeString(name);
  LookupIterator it(isolate,
                    handle(function->context()->global_object(), isolate), str,
                    LookupIterator::OWN);
  if (!it.IsFound()) return JSFunction();
  return Cast<JSFunction>(*it.GetDataValue());
}

Tagged<Object> GlobalObject(Isolate* isolate, Tagged<JSFunction> function,
                            const char* name) {
  Handle<String> str = isolate->factory()->InternalizeString(name);
  LookupIterator it(isolate,
                    handle(function->context()->global_object(), isolate), str,
                    LookupIterator::OWN);
  if (!it.IsFound()) return JSObject();
  return *it.GetDataValue();
}

bool IsPrebuiltBuiltinFunction(Isolate* isolate, Tagged<JSFunction> function,
                               Tagged<JSFunction> host_function) {
  int builtin_id = static_cast<int>(function->code(isolate)->builtin_id());
  switch (builtin_id) {
    case static_cast<int>(Builtin::kDateNow):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->date_function(), 4));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetDay):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              9));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetFullYear):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              10));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetHours):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              12));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetMinutes):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              16));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetMonth):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              18));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetSeconds):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              20));
      return true;
    case static_cast<int>(Builtin::kDatePrototypeGetTime):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->date_function()
                                                 ->prototype()),
                              22));
      return true;
    case static_cast<int>(Builtin::kArrayIteratorPrototypeNext):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              host_function->native_context()
                                  ->initial_array_iterator_prototype(),
                              1));
      return true;
    case static_cast<int>(Builtin::kIllegal):
      DCHECK_EQ(function,
                Cast<JSObject>(GlobalObject(isolate, host_function, "console"))
                    ->map()
                    ->GetConstructor());
      return true;
    case static_cast<int>(Builtin::kArrayIsArray):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->array_function(), 5));
      return true;
    case static_cast<int>(Builtin::kArrayFrom):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->array_function(), 6));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeConcat):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 3));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeFill):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 5));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeFind):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 6));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypePop):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 11));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypePush):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 12));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeReverse):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 13));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeShift):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 14));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeUnshift):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 15));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeSlice):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 16));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeSort):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 17));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeSplice):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 18));
      return true;
    case static_cast<int>(Builtin::kArrayIncludes):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 19));
      return true;
    case static_cast<int>(Builtin::kArrayIndexOf):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 20));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeJoin):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 21));
      return true;
    case static_cast<int>(Builtin::kArrayPrototypeValues):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 24));
      return true;
    case static_cast<int>(Builtin::kArrayForEach):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 26));
      return true;
    case static_cast<int>(Builtin::kArrayFilter):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 27));
      return true;
    case static_cast<int>(Builtin::kArrayMap):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 30));
      return true;
    case static_cast<int>(Builtin::kArraySome):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 32));
      return true;
    case static_cast<int>(Builtin::kArrayReduce):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_array_prototype(), 33));
      return true;
    case static_cast<int>(Builtin::kFunctionPrototypeApply):
      DCHECK_EQ(function,
                FunctionInNativeContext(
                    isolate,
                    host_function->native_context()->function_prototype(), 5));
      return true;
    case static_cast<int>(Builtin::kFastFunctionPrototypeBind):
      DCHECK_EQ(function,
                FunctionInNativeContext(
                    isolate,
                    host_function->native_context()->function_prototype(), 6));
      return true;
    case static_cast<int>(Builtin::kFunctionPrototypeCall):
      DCHECK_EQ(function,
                FunctionInNativeContext(
                    isolate,
                    host_function->native_context()->function_prototype(), 7));
      return true;
    case static_cast<int>(Builtin::kRegExpPrototypeExec):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->regexp_prototype(), 1));
      return true;
    case static_cast<int>(Builtin::kRegExpPrototypeTest):
      DCHECK_EQ(function,
                FunctionInNativeContext(
                    isolate,
                    host_function->native_context()->regexp_prototype(), 14));
      return true;
    case static_cast<int>(Builtin::kObjectPrototypeHasOwnProperty):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_object_prototype(), 3));
      return true;
    case static_cast<int>(Builtin::kObjectPrototypeGetProto):
      DCHECK_EQ(function,
                FunctionInNativeContext(
                    isolate,
                    host_function->native_context()->initial_object_prototype(),
                    10, true));
      return true;
    case static_cast<int>(Builtin::kObjectAssign):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 3));
      return true;
    case static_cast<int>(Builtin::kObjectGetOwnPropertyDescriptor):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 4));
      return true;
    case static_cast<int>(Builtin::kObjectGetOwnPropertyNames):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 6));
      return true;
    case static_cast<int>(Builtin::kObjectGetOwnPropertySymbols):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 7));
      return true;
    case static_cast<int>(Builtin::kObjectIs):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 9));
      return true;
    case static_cast<int>(Builtin::kObjectSeal):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 11));
      return true;
    case static_cast<int>(Builtin::kObjectCreate):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 12));
      return true;
    case static_cast<int>(Builtin::kObjectDefineProperty):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 14));
      return true;
    case static_cast<int>(Builtin::kObjectFreeze):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 15));
      return true;
    case static_cast<int>(Builtin::kObjectGetPrototypeOf):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 16));
      return true;
    case static_cast<int>(Builtin::kObjectIsExtensible):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 18));
      return true;
    case static_cast<int>(Builtin::kObjectKeys):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 21));
      return true;
    case static_cast<int>(Builtin::kObjectEntries):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->object_function(), 22));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeCharAt):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 7));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeCharCodeAt):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 8));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeConcat):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 10));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeEndsWith):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 11));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeIndexOf):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 16));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeLastIndexOf):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 19));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeMatch):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 22));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeReplace):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 28));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeSlice):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 31));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeSplit):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 33));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeSubstr):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 36));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeSubstring):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 37));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeStartsWith):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 39));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeToString):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 40));
      return true;
#ifdef V8_INTL_SUPPORT
    case static_cast<int>(Builtin::kStringPrototypeToLowerCaseIntl):
#else
    case static_cast<int>(Builtin::kStringPrototypeToLowerCase):
#endif
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 49));
      return true;
#ifdef V8_INTL_SUPPORT
    case static_cast<int>(Builtin::kStringPrototypeToUpperCaseIntl):
#else
    case static_cast<int>(Builtin::kStringPrototypeToUpperCase):
#endif
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 50));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeValueOf):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 51));
      return true;
    case static_cast<int>(Builtin::kStringPrototypeTrim):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_string_prototype(), 42));
      return true;
    case static_cast<int>(Builtin::kMapPrototypeGet):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->js_map_fun()
                                                 ->instance_prototype()),
                              2));
      return true;
    case static_cast<int>(Builtin::kMapPrototypeSet):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->js_map_fun()
                                                 ->instance_prototype()),
                              3));
      return true;
    case static_cast<int>(Builtin::kMapPrototypeDelete):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->js_map_fun()
                                                 ->instance_prototype()),
                              5));
      return true;
    case static_cast<int>(Builtin::kMapPrototypeEntries):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->js_map_fun()
                                                 ->instance_prototype()),
                              7));
      return true;
    case static_cast<int>(Builtin::kMapPrototypeForEach):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->js_map_fun()
                                                 ->instance_prototype()),
                              9));
      return true;
    case static_cast<int>(Builtin::kMapIteratorPrototypeNext):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              host_function->native_context()->initial_map_iterator_prototype(),
              1));
      return true;
    case static_cast<int>(Builtin::kNumberIsNaN):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->number_function(), 6));
      return true;
    case static_cast<int>(Builtin::kNumberPrototypeToFixed):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->number_function()
                                                 ->prototype()),
                              2));
      return true;
    case static_cast<int>(Builtin::kNumberPrototypeToPrecision):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->number_function()
                                                 ->prototype()),
                              3));
      return true;
    case static_cast<int>(Builtin::kNumberPrototypeToString):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->number_function()
                                                 ->prototype()),
                              4));
      return true;
    case static_cast<int>(Builtin::kNumberPrototypeValueOf):
      DCHECK_EQ(function, FunctionInNativeContext(
                              isolate,
                              Cast<JSObject>(host_function->native_context()
                                                 ->number_function()
                                                 ->prototype()),
                              5));
      return true;
    case static_cast<int>(Builtin::kSetPrototypeHas):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(
                  host_function->native_context()->js_set_fun()->prototype()),
              2));
      return true;
    case static_cast<int>(Builtin::kSetPrototypeAdd):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(
                  host_function->native_context()->js_set_fun()->prototype()),
              3));
      return true;
    case static_cast<int>(Builtin::kSetPrototypeDelete):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(
                  host_function->native_context()->js_set_fun()->prototype()),
              4));
      return true;
    case static_cast<int>(Builtin::kPromiseResolveTrampoline):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->promise_function(), 9));
      return true;
    case static_cast<int>(Builtin::kGlobalIsFinite):
    case static_cast<int>(Builtin::kGlobalIsNaN):
      return true;
    case static_cast<int>(Builtin::kReflectDefineProperty):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Reflect")),
                                        1));
      return true;
    case static_cast<int>(Builtin::kReflectGet):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Reflect")),
                                        5));
      return true;
    case static_cast<int>(Builtin::kReflectGetOwnPropertyDescriptor):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Reflect")),
                                        6));
      return true;
    case static_cast<int>(Builtin::kReflectHas):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Reflect")),
                                        8));
      return true;
    case static_cast<int>(Builtin::kJsonParse):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalObject(isolate, host_function, "JSON")), 0));
      return true;
    case static_cast<int>(Builtin::kJsonStringify):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalObject(isolate, host_function, "JSON")), 1));
      return true;
    case static_cast<int>(Builtin::kMathAbs):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalObject(isolate, host_function, "Math")), 0));
      return true;
    case static_cast<int>(Builtin::kMathAsin):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalObject(isolate, host_function, "Math")), 3));
      return true;
    case static_cast<int>(Builtin::kMathCeil):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalObject(isolate, host_function, "Math")), 8));
      return true;
    case static_cast<int>(Builtin::kMathClz32):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        11));
      return true;
    case static_cast<int>(Builtin::kMathCos):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        12));
      return true;
    case static_cast<int>(Builtin::kMathFloor):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        15));
      return true;
    case static_cast<int>(Builtin::kMathLog):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        19));
      return true;
    case static_cast<int>(Builtin::kMathLog10):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        22));
      return true;
    case static_cast<int>(Builtin::kMathMax):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        23));
      return true;
    case static_cast<int>(Builtin::kMathMin):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        24));
      return true;
    case static_cast<int>(Builtin::kMathPow):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        25));
      return true;
    case static_cast<int>(Builtin::kMathRandom):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        26));
      return true;
    case static_cast<int>(Builtin::kMathRound):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        27));
      return true;
    case static_cast<int>(Builtin::kMathSin):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        29));
      return true;
    case static_cast<int>(Builtin::kMathSqrt):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "Math")),
                                        31));
      return true;
    case static_cast<int>(Builtin::kFastConsoleAssert):
      DCHECK_EQ(function,
                FunctionInNativeContext(isolate,
                                        Cast<JSObject>(GlobalObject(
                                            isolate, host_function, "console")),
                                        15));
      return true;
    case static_cast<int>(Builtin::kTypedArrayPrototypeLength):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->typed_array_prototype(),
              4, true));
      return true;
    case static_cast<int>(Builtin::kTypedArrayPrototypeValues):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate, host_function->native_context()->typed_array_prototype(),
              8));
      return true;
    case static_cast<int>(Builtin::kWeakMapGet):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalFunction(isolate, host_function, "WeakMap")
                                 ->prototype()),
              2));
      return true;
    case static_cast<int>(Builtin::kWeakMapPrototypeSet):
      DCHECK_EQ(
          function,
          FunctionInNativeContext(
              isolate,
              Cast<JSObject>(GlobalFunction(isolate, host_function, "WeakMap")
                                 ->prototype()),
              3));
      return true;
    default:
      return false;
  }
}

bool SerializeJSFunction(Isolate* isolate, uint32_t** buffer, int* buffer_index,
                         int* buffer_length, Tagged<JSFunction> function,
                         Tagged<JSFunction> host_function,
                         bool is_callee = false) {
  if (function->code(isolate)->is_builtin()) {
    Tagged<NativeContext> native_context = host_function->native_context();
    for (int i = 0, length = native_context->length(); i < length; i++) {
      if (function == native_context->GetNoCell(i, kRelaxedLoad)) {
        AppendInt(buffer, buffer_index, buffer_length, i);
        return true;
      }
    }
    if (function->code(isolate)->builtin_id() ==
        Builtin::kHandleApiCallOrConstruct) {
      if (function->shared()->feedback_data() ==
          *isolate->factory()->undefined_value()) {
        return false;
      }
      Tagged<FixedUInt32Array> array =
          Cast<FixedUInt32Array>(function->shared()->feedback_data());
      AppendInt(buffer, buffer_index, buffer_length, 6 << 28 | array->get(0));
      return true;
    }
    if (IsPrebuiltBuiltinFunction(isolate, function, host_function)) {
      AppendInt(
          buffer, buffer_index, buffer_length,
          2 << 28 | static_cast<int>(function->code(isolate)->builtin_id()));
      return true;
    } else if (!IsScript(function->shared()->script())) {
      return false;
    }
  }
  int script_id = Cast<Script>(function->shared()->script())->id();
  Tagged<Object> object =
      function->native_context()->all_closures()->get(script_id);
  if (object == ReadOnlyRoots(isolate).empty_weak_fixed_array() ||
      !IsWeakFixedArray(object)) {
    return false;
  }
  Tagged<WeakFixedArray> closures = Cast<WeakFixedArray>(object);
  int function_literal_id =
      function->shared()->function_literal_id(kRelaxedLoad);
  if (function_literal_id < 0 || function_literal_id >= closures->length()) {
    return false;
  }
  Tagged<MaybeObject> maybe_object = closures->get(function_literal_id);
  Tagged<HeapObject> heap_object;
  if (!maybe_object.GetHeapObjectIfWeak(&heap_object) ||
      function != heap_object) {
    if (is_callee) {
      AppendInt(buffer, buffer_index, buffer_length,
                5 << 28 | 1 << 27 | script_id << 16 | function_literal_id);
      return true;
    }
    Tagged<Context> context = host_function->context();
    int i = 0;
    for (; !IsNativeContext(context); i++) {
      int j = 2, length = context->length();
      for (; j < length; j++) {
        if (function == context->GetNoCell(j, kRelaxedLoad)) {
          AppendInt(buffer, buffer_index, buffer_length, 7 << 28 | i << 16 | j);
          return true;
        }
      }
      if (j < length) break;
      context = context->previous();
    }
    return false;
  }
  AppendInt(buffer, buffer_index, buffer_length,
            5 << 28 | script_id << 16 | function_literal_id);
  return true;
}

Tagged<JSFunction> DeserializeJSFunction(Isolate* isolate,
                                         Tagged<JSFunction> function,
                                         uint32_t data,
                                         Tagged<FixedUInt32Array> data_array) {
  if (data >> 28 == 0) {
    int index = data & 0xFFFFFFF;
    if (index >= function->native_context()->length()) return JSFunction();
    return Cast<JSFunction>(
        function->native_context()->GetNoCell(index, kRelaxedLoad));
  }
  if (data >> 28 == 6) {
    Handle<JSObject> result;
    if (!TemplateInfo::ProbeInstantiationsCache<JSObject>(
             isolate, isolate->native_context(), data & 0xFFFFFFF,
             TemplateInfo::CachingMode::kLimited)
             .ToHandle(&result)) {
      return JSFunction();
    }
    if (!IsJSFunction(*result)) return JSFunction();
    return Cast<JSFunction>(*result);
  }
  if (data >> 28 == 7) {
    Tagged<Context> context = function->context();
    int previous_count = (data >> 16) & 0xFFF;
    for (int i = 0; i < previous_count; i++) context = context->previous();
    int index = data & 0xFFFF;
    Tagged<Object> object = context->GetNoCell(index, kRelaxedLoad);
    if (!IsJSFunction(object)) return JSFunction();
    return Cast<JSFunction>(object);
  }
  if (data >> 28 == 2) {
    int builtin_id = data & 0xFFFFFFF;
    Tagged<NativeContext> native_context = function->native_context();
    switch (builtin_id) {
      case static_cast<int>(Builtin::kDateNow):
        return FunctionInNativeContext(isolate, native_context->date_function(),
                                       4);
      case static_cast<int>(Builtin::kDatePrototypeGetDay):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 9);
      case static_cast<int>(Builtin::kDatePrototypeGetFullYear):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 10);
      case static_cast<int>(Builtin::kDatePrototypeGetHours):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 12);
      case static_cast<int>(Builtin::kDatePrototypeGetMinutes):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 16);
      case static_cast<int>(Builtin::kDatePrototypeGetMonth):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 18);
      case static_cast<int>(Builtin::kDatePrototypeGetSeconds):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 20);
      case static_cast<int>(Builtin::kDatePrototypeGetTime):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->date_function()->prototype()), 22);
      case static_cast<int>(Builtin::kArrayIteratorPrototypeNext):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_iterator_prototype(), 1);
      case static_cast<int>(Builtin::kIllegal):
        return Cast<JSFunction>(
            Cast<JSObject>(GlobalObject(isolate, function, "console"))
                ->map()
                ->GetConstructor());
      case static_cast<int>(Builtin::kArrayIsArray):
        return FunctionInNativeContext(isolate,
                                       native_context->array_function(), 5);
      case static_cast<int>(Builtin::kArrayFrom):
        return FunctionInNativeContext(isolate,
                                       native_context->array_function(), 6);
      case static_cast<int>(Builtin::kArrayPrototypeConcat):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 3);
      case static_cast<int>(Builtin::kArrayPrototypeFill):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 5);
      case static_cast<int>(Builtin::kArrayPrototypeFind):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 6);
      case static_cast<int>(Builtin::kArrayPrototypePop):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 11);
      case static_cast<int>(Builtin::kArrayPrototypePush):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 12);
      case static_cast<int>(Builtin::kArrayPrototypeReverse):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 13);
      case static_cast<int>(Builtin::kArrayPrototypeShift):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 14);
      case static_cast<int>(Builtin::kArrayPrototypeUnshift):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 15);
      case static_cast<int>(Builtin::kArrayPrototypeSlice):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 16);
      case static_cast<int>(Builtin::kArrayPrototypeSort):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 17);
      case static_cast<int>(Builtin::kArrayPrototypeSplice):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 18);
      case static_cast<int>(Builtin::kArrayIncludes):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 19);
      case static_cast<int>(Builtin::kArrayIndexOf):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 20);
      case static_cast<int>(Builtin::kArrayPrototypeJoin):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 21);
      case static_cast<int>(Builtin::kArrayPrototypeValues):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 24);
      case static_cast<int>(Builtin::kArrayForEach):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 26);
      case static_cast<int>(Builtin::kArrayFilter):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 27);
      case static_cast<int>(Builtin::kArrayMap):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 30);
      case static_cast<int>(Builtin::kArraySome):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 32);
      case static_cast<int>(Builtin::kArrayReduce):
        return FunctionInNativeContext(
            isolate, native_context->initial_array_prototype(), 33);
      case static_cast<int>(Builtin::kFunctionPrototypeApply):
        return FunctionInNativeContext(isolate,
                                       native_context->function_prototype(), 5);
      case static_cast<int>(Builtin::kFastFunctionPrototypeBind):
        return FunctionInNativeContext(isolate,
                                       native_context->function_prototype(), 6);
      case static_cast<int>(Builtin::kFunctionPrototypeCall):
        return FunctionInNativeContext(isolate,
                                       native_context->function_prototype(), 7);
      case static_cast<int>(Builtin::kRegExpPrototypeExec):
        return FunctionInNativeContext(isolate,
                                       native_context->regexp_prototype(), 1);
      case static_cast<int>(Builtin::kRegExpPrototypeTest):
        return FunctionInNativeContext(isolate,
                                       native_context->regexp_prototype(), 14);
      case static_cast<int>(Builtin::kObjectPrototypeHasOwnProperty):
        return FunctionInNativeContext(
            isolate, native_context->initial_object_prototype(), 3);
      case static_cast<int>(Builtin::kObjectPrototypeGetProto):
        return FunctionInNativeContext(
            isolate, native_context->initial_object_prototype(), 10, true);
      case static_cast<int>(Builtin::kObjectAssign):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 3);
      case static_cast<int>(Builtin::kObjectGetOwnPropertyDescriptor):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 4);
      case static_cast<int>(Builtin::kObjectGetOwnPropertyNames):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 6);
      case static_cast<int>(Builtin::kObjectGetOwnPropertySymbols):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 7);
      case static_cast<int>(Builtin::kObjectIs):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 9);
      case static_cast<int>(Builtin::kObjectSeal):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 11);
      case static_cast<int>(Builtin::kObjectCreate):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 12);
      case static_cast<int>(Builtin::kObjectDefineProperty):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 14);
      case static_cast<int>(Builtin::kObjectFreeze):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 15);
      case static_cast<int>(Builtin::kObjectGetPrototypeOf):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 16);
      case static_cast<int>(Builtin::kObjectIsExtensible):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 18);
      case static_cast<int>(Builtin::kObjectKeys):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 21);
      case static_cast<int>(Builtin::kObjectEntries):
        return FunctionInNativeContext(isolate,
                                       native_context->object_function(), 22);
      case static_cast<int>(Builtin::kStringPrototypeCharAt):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 7);
      case static_cast<int>(Builtin::kStringPrototypeCharCodeAt):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 8);
      case static_cast<int>(Builtin::kStringPrototypeConcat):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 10);
      case static_cast<int>(Builtin::kStringPrototypeEndsWith):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 11);
      case static_cast<int>(Builtin::kStringPrototypeIndexOf):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 16);
      case static_cast<int>(Builtin::kStringPrototypeLastIndexOf):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 19);
      case static_cast<int>(Builtin::kStringPrototypeMatch):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 22);
      case static_cast<int>(Builtin::kStringPrototypeReplace):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 28);
      case static_cast<int>(Builtin::kStringPrototypeSlice):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 31);
      case static_cast<int>(Builtin::kStringPrototypeSplit):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 33);
      case static_cast<int>(Builtin::kStringPrototypeSubstr):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 36);
      case static_cast<int>(Builtin::kStringPrototypeSubstring):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 37);
      case static_cast<int>(Builtin::kStringPrototypeStartsWith):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 39);
      case static_cast<int>(Builtin::kStringPrototypeToString):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 40);
      case static_cast<int>(Builtin::kStringPrototypeTrim):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 42);
#ifdef V8_INTL_SUPPORT
      case static_cast<int>(Builtin::kStringPrototypeToLowerCaseIntl):
#else
      case static_cast<int>(Builtin::kStringPrototypeToLowerCase):
#endif
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 49);
#ifdef V8_INTL_SUPPORT
      case static_cast<int>(Builtin::kStringPrototypeToUpperCaseIntl):
#else
      case static_cast<int>(Builtin::kStringPrototypeToUpperCase):
#endif
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 50);
      case static_cast<int>(Builtin::kStringPrototypeValueOf):
        return FunctionInNativeContext(
            isolate, native_context->initial_string_prototype(), 51);
      case static_cast<int>(Builtin::kMapPrototypeGet):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->js_map_fun()->instance_prototype()),
            2);
      case static_cast<int>(Builtin::kMapPrototypeSet):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->js_map_fun()->instance_prototype()),
            3);
      case static_cast<int>(Builtin::kMapPrototypeDelete):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->js_map_fun()->instance_prototype()),
            5);
      case static_cast<int>(Builtin::kMapPrototypeEntries):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->js_map_fun()->instance_prototype()),
            7);
      case static_cast<int>(Builtin::kMapPrototypeForEach):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->js_map_fun()->instance_prototype()),
            9);
      case static_cast<int>(Builtin::kMapIteratorPrototypeNext):
        return FunctionInNativeContext(
            isolate, native_context->initial_map_iterator_prototype(), 1);
      case static_cast<int>(Builtin::kNumberIsNaN):
        return FunctionInNativeContext(isolate,
                                       native_context->number_function(), 6);
      case static_cast<int>(Builtin::kNumberPrototypeToFixed):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->number_function()->prototype()), 2);
      case static_cast<int>(Builtin::kNumberPrototypeToPrecision):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->number_function()->prototype()), 3);
      case static_cast<int>(Builtin::kNumberPrototypeToString):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->number_function()->prototype()), 4);
      case static_cast<int>(Builtin::kNumberPrototypeValueOf):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(native_context->number_function()->prototype()), 5);
      case static_cast<int>(Builtin::kSetPrototypeHas):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(native_context->js_set_fun()->prototype()),
            2);
      case static_cast<int>(Builtin::kSetPrototypeAdd):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(native_context->js_set_fun()->prototype()),
            3);
      case static_cast<int>(Builtin::kSetPrototypeDelete):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(native_context->js_set_fun()->prototype()),
            4);
      case static_cast<int>(Builtin::kPromiseResolveTrampoline):
        return FunctionInNativeContext(isolate,
                                       native_context->promise_function(), 9);
      case static_cast<int>(Builtin::kGlobalIsFinite):
        return GlobalFunction(isolate, function, "isFinite");
      case static_cast<int>(Builtin::kGlobalIsNaN):
        return GlobalFunction(isolate, function, "isNaN");
      case static_cast<int>(Builtin::kReflectDefineProperty):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Reflect")),
            1);
      case static_cast<int>(Builtin::kReflectGet):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Reflect")),
            5);
      case static_cast<int>(Builtin::kReflectGetOwnPropertyDescriptor):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Reflect")),
            6);
      case static_cast<int>(Builtin::kReflectHas):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Reflect")),
            8);
      case static_cast<int>(Builtin::kJsonParse):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "JSON")),
            0);
      case static_cast<int>(Builtin::kJsonStringify):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "JSON")),
            1);
      case static_cast<int>(Builtin::kMathAbs):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            0);
      case static_cast<int>(Builtin::kMathAsin):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            3);
      case static_cast<int>(Builtin::kMathCeil):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            8);
      case static_cast<int>(Builtin::kMathClz32):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            11);
      case static_cast<int>(Builtin::kMathCos):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            12);
      case static_cast<int>(Builtin::kMathFloor):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            15);
      case static_cast<int>(Builtin::kMathLog):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            19);
      case static_cast<int>(Builtin::kMathLog10):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            22);
      case static_cast<int>(Builtin::kMathMax):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            23);
      case static_cast<int>(Builtin::kMathMin):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            24);
      case static_cast<int>(Builtin::kMathPow):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            25);
      case static_cast<int>(Builtin::kMathRandom):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            26);
      case static_cast<int>(Builtin::kMathRound):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            27);
      case static_cast<int>(Builtin::kMathSin):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            29);
      case static_cast<int>(Builtin::kMathSqrt):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "Math")),
            31);
      case static_cast<int>(Builtin::kFastConsoleAssert):
        return FunctionInNativeContext(
            isolate, Cast<JSObject>(GlobalObject(isolate, function, "console")),
            15);
      case static_cast<int>(Builtin::kTypedArrayPrototypeLength):
        return FunctionInNativeContext(
            isolate, native_context->typed_array_prototype(), 4, true);
      case static_cast<int>(Builtin::kTypedArrayPrototypeValues):
        return FunctionInNativeContext(
            isolate, native_context->typed_array_prototype(), 8);
      case static_cast<int>(Builtin::kWeakMapGet):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(
                GlobalFunction(isolate, function, "WeakMap")->prototype()),
            2);
      case static_cast<int>(Builtin::kWeakMapPrototypeSet):
        return FunctionInNativeContext(
            isolate,
            Cast<JSObject>(
                GlobalFunction(isolate, function, "WeakMap")->prototype()),
            3);
      default:
        return JSFunction();
    }
  }
  if (data >> 28 == 5) {
    int script_id = (data >> 16) & 0x7FF, function_literal_id = data & 0xFFFF;
    Tagged<Object> object =
        function->native_context()->all_closures()->get(script_id);
    if (object == ReadOnlyRoots(isolate).empty_weak_fixed_array() ||
        !IsWeakFixedArray(object)) {
      return JSFunction();
    }
    Tagged<WeakFixedArray> closures = Cast<WeakFixedArray>(object);
    DCHECK_LT(function_literal_id, closures->length());
    Tagged<MaybeObject> maybe_object = closures->get(function_literal_id);
    if (maybe_object.IsCleared()) return JSFunction();
    Tagged<HeapObject> heap_object;
    if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
      DCHECK_EQ(heap_object, *isolate->factory()->undefined_value());
      Tagged<FixedUInt32Array> first_function_data_array =
          Cast<FixedUInt32Array>(function->shared()->feedback_data());
      first_function_data_array->set(
          0, first_function_data_array->get(0) | 1 << 30);
      return JSFunction();
    }
    if (!maybe_object.GetHeapObjectIfWeak(&heap_object)) return JSFunction();
    DCHECK(IsJSFunction(heap_object));
    return Cast<JSFunction>(heap_object);
  }
  return JSFunction();
}

bool SerializeAccessorPair(Isolate* isolate, uint32_t** buffer,
                           int* buffer_index, int* buffer_length,
                           Tagged<AccessorPair> pair,
                           Tagged<JSFunction> function) {
  if (!IsJSFunction(pair->getter())) return false;
  if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                           Cast<JSFunction>(pair->getter()), function)) {
    return false;
  }
  if (pair->setter() != *isolate->factory()->null_value()) return false;
  return true;
}

Tagged<HeapObject> DeserializeAccessorPair(Isolate* isolate,
                                           Tagged<JSFunction> host_function,
                                           Tagged<FixedUInt32Array> data_array,
                                           int* data_index) {
  Tagged<JSFunction> function = DeserializeJSFunction(
      isolate, host_function, data_array->get((*data_index)++), data_array);
  if (function.is_null()) return HeapObject();
  Tagged<AccessorPair> accessor_pair = *isolate->factory()->NewAccessorPair();
  accessor_pair->set_getter(function);
  accessor_pair->set_setter(*isolate->factory()->null_value());
  return accessor_pair;
}

bool SerializeSymbol(Isolate* isolate, uint32_t** buffer, int* buffer_index,
                     int* buffer_length, Tagged<Symbol> symbol) {
  if (symbol == *isolate->factory()->iterator_symbol()) {
    AppendInt(buffer, buffer_index, buffer_length, 0);
  } else if (symbol == *isolate->factory()->is_concat_spreadable_symbol()) {
    AppendInt(buffer, buffer_index, buffer_length, 1);
  } else if (symbol == *isolate->factory()->to_string_tag_symbol()) {
    AppendInt(buffer, buffer_index, buffer_length, 2);
  } else if (symbol == *isolate->factory()->to_primitive_symbol()) {
    AppendInt(buffer, buffer_index, buffer_length, 3);
  } else if (symbol == *isolate->factory()->has_instance_symbol()) {
    AppendInt(buffer, buffer_index, buffer_length, 4);
  } else {
    AppendInt(buffer, buffer_index, buffer_length, 5);
    AppendInt(buffer, buffer_index, buffer_length, symbol->flags());
    if (IsUndefined(symbol->description())) {
      AppendInt(buffer, buffer_index, buffer_length, 0);
    } else {
      AppendInt(buffer, buffer_index, buffer_length, 1);
      AppendString(buffer, buffer_index, buffer_length,
                   Cast<String>(symbol->description()));
    }
  }
  return true;
}

Handle<Symbol> DeserializeSymbol(Isolate* isolate,
                                 Tagged<FixedUInt32Array> data_array,
                                 int* data_index) {
  int index = data_array->get((*data_index)++);
  switch (index) {
    case 0:
      return isolate->factory()->iterator_symbol();
    case 1:
      return isolate->factory()->is_concat_spreadable_symbol();
    case 2:
      return isolate->factory()->to_string_tag_symbol();
    case 3:
      return isolate->factory()->to_primitive_symbol();
    case 4:
      return isolate->factory()->has_instance_symbol();
    case 5: {
      Handle<Symbol> symbol =
          isolate->factory()->NewSymbol(AllocationType::kOld);
      symbol->set_flags(data_array->get((*data_index)++));
      int type = data_array->get((*data_index)++);
      if (type == 0) {
        symbol->set_description(*isolate->factory()->undefined_value());
      } else if (type == 1) {
        int str_length = data_array->get((*data_index)++);
        int str_length_with_padding =
            str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
        char* str_char = new char[str_length_with_padding];
        for (int j = 0; j < str_length_with_padding / 4; j++) {
          *reinterpret_cast<uint32_t*>(str_char + j * 4) =
              data_array->get((*data_index)++);
        }
        Handle<String> str = isolate->factory()->InternalizeString(str_char);
        symbol->set_description(*str);
      } else {
        return isolate->factory()->uninitialized_symbol();
      }
      return symbol;
    }
    default:
      return isolate->factory()->uninitialized_symbol();
  }
}

bool SerializeMap(Isolate* isolate, uint32_t** buffer, int* buffer_index,
                  int* buffer_length, Tagged<Map> map,
                  Tagged<JSFunction> function,
                  base::SmallVector<Tagged<Map>, 8>& serialized_maps,
                  base::SmallVector<int, 8>& serialized_maps_index,
                  int slot_index, int type) {
  size_t serialized_maps_size = serialized_maps.size();
  for (size_t i = 0; i < serialized_maps_size; i++) {
    if (map == serialized_maps[i]) {
      AppendInt(buffer, buffer_index, buffer_length,
                0 << 28 | serialized_maps_index[i] << 10 | static_cast<int>(i));
      return true;
    }
  }
#if V8_STATIC_ROOTS_BOOL
  if (ReadOnlyHeap::Contains(map)) {
    for (int i = 0, size = StaticReadOnlyRootsPointerTable.size(); i < size;
         i++) {
      if (Tagged<Object>(V8HeapCompressionScheme::DecompressTagged(
              StaticReadOnlyRootsPointerTable[i])) == map) {
        AppendInt(buffer, buffer_index, buffer_length,
                  1 << 28 |
                      map->instance_descriptors()->number_of_entries() << 10 |
                      static_cast<int>(serialized_maps.size()));
        AppendInt(buffer, buffer_index, buffer_length, i);
        serialized_maps.push_back(map);
        if (slot_index == -1) {
          serialized_maps_index.push_back(0x3FFFF);
        } else {
          serialized_maps_index.push_back(slot_index << 4 | type);
        }
        return true;
      }
    }
    UNREACHABLE();
  }
#endif  // V8_STATIC_ROOTS_BOOL
  Tagged<NativeContext> native_context = function->native_context();
  for (int i = 0, length = native_context->length(); i < length; i++) {
    if (IsMap(native_context->GetNoCell(i, kRelaxedLoad)) &&
        map == native_context->GetNoCell(i, kRelaxedLoad)) {
      AppendInt(buffer, buffer_index, buffer_length,
                2 << 28 |
                    map->instance_descriptors()->number_of_entries() << 10 |
                    static_cast<int>(serialized_maps.size()));
      AppendInt(buffer, buffer_index, buffer_length, i);
      serialized_maps.push_back(map);
      if (slot_index == -1) {
        serialized_maps_index.push_back(0x3FFFF);
      } else {
        serialized_maps_index.push_back(slot_index << 4 | type);
      }
      return true;
    }
    if (IsHeapObject(native_context->GetNoCell(i)) &&
        map == Cast<HeapObject>(native_context->GetNoCell(i))->map()) {
      AppendInt(buffer, buffer_index, buffer_length,
                2 << 28 |
                    map->instance_descriptors()->number_of_entries() << 10 |
                    static_cast<int>(serialized_maps.size()));
      AppendInt(buffer, buffer_index, buffer_length, 1 << 23 | i);
      serialized_maps.push_back(map);
      if (slot_index == -1) {
        serialized_maps_index.push_back(0x3FFFF);
      } else {
        serialized_maps_index.push_back(slot_index << 4 | type);
      }
      return true;
    }
    if (IsJSFunction(native_context->GetNoCell(i, kRelaxedLoad)) &&
        Cast<JSFunction>(native_context->GetNoCell(i, kRelaxedLoad))
            ->map()
            ->has_prototype_slot() &&
        map == Cast<JSFunction>(native_context->GetNoCell(i, kRelaxedLoad))
                   ->initial_map()) {
      AppendInt(buffer, buffer_index, buffer_length,
                2 << 28 |
                    map->instance_descriptors()->number_of_entries() << 10 |
                    static_cast<int>(serialized_maps.size()));
      AppendInt(buffer, buffer_index, buffer_length, i);
      serialized_maps.push_back(map);
      if (slot_index == -1) {
        serialized_maps_index.push_back(0x3FFFF);
      } else {
        serialized_maps_index.push_back(slot_index << 4 | type);
      }
      return true;
    }
  }
  if (map->may_have_interesting_properties()) {
    if (map == Cast<JSObject>(GlobalObject(isolate, function, "Math"))->map()) {
      AppendInt(buffer, buffer_index, buffer_length,
                7 << 28 | map->instance_descriptors()->number_of_entries()
                              << 10);
      return true;
    } else if (map == Cast<JSObject>(GlobalObject(isolate, function, "console"))
                          ->map()) {
      AppendInt(buffer, buffer_index, buffer_length,
                7 << 28 | 1 << 10 |
                    map->instance_descriptors()->number_of_entries() << 10);
      return true;
    } else if (map == Cast<JSObject>(GlobalObject(isolate, function, "Reflect"))
                          ->map()) {
      AppendInt(buffer, buffer_index, buffer_length,
                7 << 28 | 2 << 10 |
                    map->instance_descriptors()->number_of_entries() << 10);
      return true;
    }
  }
  if (map->is_dictionary_map()) return false;
  int number_of_own_descriptors = map->NumberOfOwnDescriptors();
  if (map->instance_type() == JS_ARRAY_TYPE) {
    if (map->elements_kind() >= HOLEY_DOUBLE_ELEMENTS) return false;
    AppendInt(buffer, buffer_index, buffer_length,
              3 << 28 | map->instance_descriptors()->number_of_entries() << 10 |
                  static_cast<int>(serialized_maps.size()));
    AppendInt(buffer, buffer_index, buffer_length,
              static_cast<int>(map->elements_kind()) << 20 |
                  number_of_own_descriptors);
  } else if (map->instance_type() == JS_BOUND_FUNCTION_TYPE) {
    return false;
  } else {
    DCHECK(IsJSFunction(map->GetConstructor()));
    Tagged<JSFunction> constructor = Cast<JSFunction>(map->GetConstructor());
    if (!constructor->has_prototype_slot()) return false;
    if (constructor->initial_map()->NumberOfOwnDescriptors() > 0 &&
        constructor->initial_map()->NumberOfOwnDescriptors() !=
            constructor->map()->NumberOfOwnDescriptors() &&
        number_of_own_descriptors !=
            constructor->initial_map()->NumberOfOwnDescriptors()) {
      Tagged<HeapObject> back_pointer = map->GetBackPointer();
      while (back_pointer != constructor->initial_map()) {
        if (back_pointer == *isolate->factory()->undefined_value()) {
          return false;
        }
        if (!IsMap(back_pointer)) return false;
        back_pointer = Cast<Map>(back_pointer)->GetBackPointer();
      }
    }
    if (map->instance_descriptors()->number_of_entries() -
            number_of_own_descriptors >=
        256) {
      return false;
    }
    bool constructor_is_native_context_function =
        constructor == native_context->object_function();
    AppendInt(
        buffer, buffer_index, buffer_length,
        (constructor_is_native_context_function
             ? ((map->GetInObjectProperties() > number_of_own_descriptors &&
                 map->GetInObjectProperties() * 4 + JSObject::kHeaderSize !=
                     map->instance_size())
                    ? 4
                    : 5)
             : 6)
                << 28 |
            map->instance_descriptors()->number_of_entries() << 10 |
            static_cast<int>(serialized_maps.size()));
    AppendInt(buffer, buffer_index, buffer_length,
              (IsJSObjectMap(map) ? map->GetInObjectProperties() : 0) << 10 |
                  number_of_own_descriptors);
    if (!constructor_is_native_context_function) {
      DCHECK(IsJSObject(map->prototype()));
      Tagged<JSObject> prototype = Cast<JSObject>(map->prototype());
      DCHECK(IsJSFunction(prototype->map()->GetConstructor()));
      Tagged<JSFunction> prototype_constructor =
          Cast<JSFunction>(prototype->map()->GetConstructor());
      if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                               prototype_constructor, function)) {
        return false;
      }
      if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                               constructor, function)) {
        return false;
      }
      AppendInt(buffer, buffer_index, buffer_length,
                constructor->initial_map()->instance_size());
    }
    if (constructor_is_native_context_function &&
        map->instance_size() == JSObject::kHeaderSize) {
      return false;
    }
  }
  Tagged<DescriptorArray> descs = map->instance_descriptors();
  for (InternalIndex i : map->IterateOwnDescriptors()) {
    Tagged<Name> key = descs->GetKey(i);
    if (IsSymbol(key)) {
      AppendInt(buffer, buffer_index, buffer_length, 0);
      if (!SerializeSymbol(isolate, buffer, buffer_index, buffer_length,
                           Cast<Symbol>(key))) {
        return false;
      }
    } else if (IsString(key)) {
      AppendInt(buffer, buffer_index, buffer_length, 1);
      Tagged<String> str = Cast<String>(key);
      if (!str->IsOneByteRepresentation()) return false;
      AppendString(buffer, buffer_index, buffer_length, str);
    }
    PropertyDetails details = descs->GetDetails(i);
    if (details.location() == PropertyLocation::kDescriptor) {
      Tagged<Object> value = descs->GetStrongValue(i);
      if (IsAccessorPair(value)) {
        AppendInt(buffer, buffer_index, buffer_length,
                  details.attributes() << 20 | 1);
      } else if (IsAccessorInfo(value)) {
        if (value == native_context->js_array_packed_elements_map()
                         ->instance_descriptors()
                         ->GetStrongValue(InternalIndex(0))) {
          AppendInt(buffer, buffer_index, buffer_length, 3);
        } else if (value == native_context->function_function()
                                ->initial_map()
                                ->instance_descriptors()
                                ->GetStrongValue(InternalIndex(0))) {
          AppendInt(buffer, buffer_index, buffer_length, 2);
        } else if (value == native_context->function_function()
                                ->initial_map()
                                ->instance_descriptors()
                                ->GetStrongValue(InternalIndex(1))) {
          AppendInt(buffer, buffer_index, buffer_length, 2);
        } else if (value == native_context->function_function()
                                ->initial_map()
                                ->instance_descriptors()
                                ->GetStrongValue(InternalIndex(2))) {
          AppendInt(buffer, buffer_index, buffer_length, 2);
        } else if (value == native_context->function_function()
                                ->initial_map()
                                ->instance_descriptors()
                                ->GetStrongValue(InternalIndex(3))) {
          AppendInt(buffer, buffer_index, buffer_length, 2);
        } else if (value == native_context->function_function()
                                ->initial_map()
                                ->instance_descriptors()
                                ->GetStrongValue(InternalIndex(4))) {
          if (i.as_int() == 2) {
            AppendInt(buffer, buffer_index, buffer_length, 4);
          } else {
            AppendInt(buffer, buffer_index, buffer_length, 5);
          }
        } else if (value ==
                   native_context->bound_function_with_constructor_map()
                       ->instance_descriptors()
                       ->GetStrongValue(InternalIndex(0))) {
          AppendInt(buffer, buffer_index, buffer_length, 2);
        } else if (value ==
                   native_context->bound_function_with_constructor_map()
                       ->instance_descriptors()
                       ->GetStrongValue(InternalIndex(1))) {
          AppendInt(buffer, buffer_index, buffer_length, 6);
        } else {
          return false;
        }
      } else {
        UNREACHABLE();
      }
    } else {
      AppendInt(buffer, buffer_index, buffer_length, 0);
      // bit 28~31: Representation, bit 20~27: PropertyAttributes, bit 0:
      // constness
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
          DCHECK(map != field_type_map);
          AppendInt(buffer, buffer_index, buffer_length,
                    details.representation().kind() << 28 |
                        details.attributes() << 20 | 0xFE << 12 |
                        (constness == PropertyConstness::kConst ? 1 : 0));
          if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                            field_type_map, function, serialized_maps,
                            serialized_maps_index, -1, -1)) {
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
  }
  serialized_maps.push_back(map);
  if (slot_index == -1) {
    serialized_maps_index.push_back(0x3FFFF);
  } else {
    serialized_maps_index.push_back(slot_index << 4 | type);
  }
  return true;
}

Tagged<Map> GetMapFromFeedbackVector(Tagged<FeedbackVector> vector,
                                     FeedbackSlot slot, int type) {
  Tagged<MaybeObject> maybe_object = vector->Get(slot);
  Tagged<HeapObject> heap_object;
  if (type == 0) {
    if (!maybe_object.GetHeapObjectIfWeak(&heap_object) ||
        !IsMap(heap_object)) {
      return Map();
    }
    return Cast<Map>(heap_object);
  }
  FeedbackSlot slot_extra = slot.WithOffset(1);
  Tagged<MaybeObject> maybe_object_extra = vector->Get(slot_extra);
  if (type == 1) {
    if (!maybe_object_extra.GetHeapObjectIfWeak(&heap_object) ||
        !IsMap(heap_object)) {
      return Map();
    }
    return Cast<Map>(heap_object);
  }
  if (!maybe_object.GetHeapObjectIfStrong(&heap_object) ||
      !IsWeakFixedArray(heap_object)) {
    if (!maybe_object_extra.GetHeapObjectIfStrong(&heap_object) ||
        !IsWeakFixedArray(heap_object)) {
      return Map();
    }
  }
  Tagged<WeakFixedArray> array = Cast<WeakFixedArray>(heap_object);
  Tagged<MaybeObject> maybe_object_in_array = array->get(type - 2);
  Tagged<HeapObject> heap_object_in_array;
  if (!maybe_object_in_array.GetHeapObjectIfWeak(&heap_object_in_array)) {
    return Map();
  }
  if (!IsMap(heap_object_in_array)) return Map();
  return Cast<Map>(heap_object_in_array);
}

Tagged<Map> DeserializeMap(Isolate* isolate, Tagged<JSFunction> function,
                           Tagged<FixedUInt32Array> data_array, int* data_index,
                           base::SmallVector<Tagged<Map>, 8>& deserialized_maps,
                           Tagged<FeedbackVector> vector) {
  uint32_t first_data = data_array->get((*data_index)++);
  int deserialized_maps_index = first_data & 0x3FF;
  if (first_data >> 28 == 0) {
    if (static_cast<int>(deserialized_maps.size()) > deserialized_maps_index &&
        !deserialized_maps[deserialized_maps_index].is_null()) {
      return deserialized_maps[deserialized_maps_index];
    }
    if (((first_data >> 10) & 0x3FFFF) == 0x3FFFF) return Map();
    int slot_index = (first_data >> 14) & 0xFFFF,
        type = (first_data >> 10) & 0xF;
    return GetMapFromFeedbackVector(vector, FeedbackSlot(slot_index), type);
  }
#if V8_STATIC_ROOTS_BOOL
  if (first_data >> 28 == 1) {
    uint32_t second_data = data_array->get((*data_index)++);
    Tagged<Map> map =
        Cast<Map>(Tagged<Object>(V8HeapCompressionScheme::DecompressTagged(
            StaticReadOnlyRootsPointerTable[second_data & 0xFFFFFF])));
    for (int i = static_cast<int>(deserialized_maps.size());
         i < deserialized_maps_index; i++) {
      deserialized_maps.push_back(Map());
    }
    deserialized_maps.push_back(map);
    return map;
  }
#endif  // V8_STATIC_ROOTS_BOOL
  Handle<NativeContext> native_context =
      handle(function->native_context(), isolate);
  if (first_data >> 28 == 2) {
    uint32_t second_data = data_array->get((*data_index)++);
    int index = second_data & 0x7FFFFF;
    if (IsMap(native_context->GetNoCell(index, kRelaxedLoad))) {
      Tagged<Map> map =
          Cast<Map>(native_context->GetNoCell(index, kRelaxedLoad));
      for (int i = static_cast<int>(deserialized_maps.size());
           i < deserialized_maps_index; i++) {
        deserialized_maps.push_back(Map());
      }
      deserialized_maps.push_back(map);
      return map;
    }
    Tagged<Map> map;
    if (second_data & 1 << 23) {
      map = Cast<HeapObject>(native_context->GetNoCell(index, kRelaxedLoad))
                ->map();
    } else {
      map = Cast<JSFunction>(native_context->GetNoCell(index, kRelaxedLoad))
                ->initial_map();
    }
    for (int i = static_cast<int>(deserialized_maps.size());
         i < deserialized_maps_index; i++) {
      deserialized_maps.push_back(Map());
    }
    deserialized_maps.push_back(map);
    return map;
  }
  if (first_data >> 28 == 7) {
    if ((first_data & 0xFFFFFFF) == 0) {
      return Cast<JSObject>(GlobalObject(isolate, function, "Math"))->map();
    } else if ((first_data & 0xFFFFFFF) == 1) {
      return Cast<JSObject>(GlobalObject(isolate, function, "console"))->map();
    } else if ((first_data & 0xFFFFFFF) == 2) {
      return Cast<JSObject>(GlobalObject(isolate, function, "Reflect"))->map();
    } else {
      return Map();
    }
  }
  Handle<Map> transition_map;
  uint32_t second_data = data_array->get((*data_index)++);
  int number_of_own_descriptors = second_data & 0x3FF,
      in_object_properties = (second_data >> 10) & 0x3FF,
      constructor_number_of_own_descriptors = 0;
  if (first_data >> 28 == 4) {
    transition_map =
        Handle<Map>(native_context->object_function()->initial_map(), isolate);
  } else if (first_data >> 28 == 5) {
    transition_map = isolate->factory()->ObjectLiteralMapFromCache(
        native_context, in_object_properties);
  } else if (first_data >> 28 == 6) {
    uint32_t function_data = data_array->get((*data_index)++);
    Tagged<JSFunction> prototype_constructor =
        DeserializeJSFunction(isolate, function, function_data, data_array);
    if (prototype_constructor.is_null()) return Map();
    function_data = data_array->get((*data_index)++);
    Tagged<JSFunction> constructor =
        DeserializeJSFunction(isolate, function, function_data, data_array);
    if (constructor.is_null()) {
      Tagged<FixedUInt32Array> first_function_data_array =
          Cast<FixedUInt32Array>(function->shared()->feedback_data());
      first_function_data_array->set(
          0, first_function_data_array->get(0) | 1 << 30);
      return Map();
    }
    if (!constructor->has_prototype_slot()) {
      Tagged<FixedUInt32Array> first_function_data_array =
          Cast<FixedUInt32Array>(function->shared()->feedback_data());
      first_function_data_array->set(
          0, first_function_data_array->get(0) | 1 << 30);
      return Map();
    }
    JSFunction::EnsureHasInitialMap(isolate,
                                    Handle<JSFunction>(constructor, isolate));
    int constructor_initial_map_size = data_array->get((*data_index)++);
    if (constructor->initial_map()->instance_size() !=
        constructor_initial_map_size) {
      Tagged<FixedUInt32Array> first_function_data_array =
          Cast<FixedUInt32Array>(function->shared()->feedback_data());
      first_function_data_array->set(
          0, first_function_data_array->get(0) | 1 << 30);
      return Map();
    }
    if (prototype_constructor->has_prototype_slot() &&
        prototype_constructor->has_initial_map() &&
        prototype_constructor->initial_map()->GetConstructor() == constructor) {
      if (!prototype_constructor->has_prototype_slot()) return Map();
      if (Cast<JSObject>(prototype_constructor->initial_map()->prototype())
              ->map()
              ->GetConstructor() != prototype_constructor) {
        return Map();
      }
      transition_map =
          Handle<Map>(prototype_constructor->initial_map(), isolate);
      constructor_number_of_own_descriptors =
          prototype_constructor->initial_map()->NumberOfOwnDescriptors();
    } else if (IsJSObject(constructor->initial_map()->prototype()) &&
               Cast<JSObject>(constructor->initial_map()->prototype())
                       ->map()
                       ->GetConstructor() == prototype_constructor) {
      transition_map = Handle<Map>(constructor->initial_map(), isolate);
      constructor_number_of_own_descriptors =
          constructor->initial_map()->NumberOfOwnDescriptors();
    } else {
      Tagged<FixedUInt32Array> first_function_data_array =
          Cast<FixedUInt32Array>(function->shared()->feedback_data());
      first_function_data_array->set(
          0, first_function_data_array->get(0) | 1 << 30);
      return Map();
    }
  } else if (first_data >> 28 == 3) {
    constructor_number_of_own_descriptors = 1;
    int elements_kind = (second_data >> 20) & 0xF;
    switch (elements_kind) {
      case static_cast<int>(PACKED_SMI_ELEMENTS):
        transition_map = Handle<Map>(
            native_context->js_array_packed_smi_elements_map(), isolate);
        break;
      case static_cast<int>(HOLEY_SMI_ELEMENTS):
        transition_map = Handle<Map>(
            native_context->js_array_holey_smi_elements_map(), isolate);
        break;
      case static_cast<int>(PACKED_ELEMENTS):
        transition_map = Handle<Map>(
            native_context->js_array_packed_elements_map(), isolate);
        break;
      case static_cast<int>(HOLEY_ELEMENTS):
        transition_map =
            Handle<Map>(native_context->js_array_holey_elements_map(), isolate);
        break;
      case static_cast<int>(PACKED_DOUBLE_ELEMENTS):
        transition_map = Handle<Map>(
            native_context->js_array_packed_double_elements_map(), isolate);
        break;
      case static_cast<int>(HOLEY_DOUBLE_ELEMENTS):
        transition_map = Handle<Map>(
            native_context->js_array_holey_double_elements_map(), isolate);
        break;
      default:
        return Map();
    }
  } else {
    return Map();
  }
  for (int i = 0; i < number_of_own_descriptors; i++) {
    int key_type = data_array->get((*data_index)++);
    Handle<Name> key;
    if (key_type == 0) {
      key = DeserializeSymbol(isolate, data_array, data_index);
      if (*key == *isolate->factory()->uninitialized_symbol()) {
        return Map();
      }
    } else {
      int str_length = data_array->get((*data_index)++);
      int str_length_with_padding =
          str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
      char* str_char = new char[str_length_with_padding];
      for (int j = 0; j < str_length_with_padding / 4; j++) {
        *reinterpret_cast<uint32_t*>(str_char + j * 4) =
            data_array->get((*data_index)++);
      }
      key = isolate->factory()->InternalizeString(str_char);
      delete[] str_char;
    }
    uint32_t location = data_array->get((*data_index)++);
    if (location) {
      int type = (location & 0xFFFFF);
      if (type == 1) {
        PropertyAttributes attributes =
            static_cast<PropertyAttributes>((location >> 20) & 0xFF);
        MaybeHandle<Map> maybe_transition =
            TransitionsAccessor::SearchTransition(isolate, transition_map, *key,
                                                  PropertyKind::kAccessor,
                                                  attributes);
        if (!maybe_transition.ToHandle(&transition_map)) {
          Tagged<FixedUInt32Array> first_function_data_array =
              Cast<FixedUInt32Array>(function->shared()->feedback_data());
          first_function_data_array->set(
              0, first_function_data_array->get(0) | 1 << 30);
          return Map();
        }
      } else if (type == 2) {
        continue;
      } else if (type == 3) {
        *transition_map = native_context->js_array_packed_elements_map();
      } else if (type == 4) {
        *transition_map = native_context->function_function()->map();
      } else if (type == 5) {
        *transition_map = native_context->function_function()->initial_map();
      } else if (type == 6) {
        *transition_map = native_context->bound_function_with_constructor_map();
      } else {
        return Map();
      }
    } else {
      uint32_t details = data_array->get((*data_index)++);
      PropertyAttributes attributes =
          static_cast<PropertyAttributes>((details >> 20) & 0xFF);
      // Todo: Do below thing only if below maybe_transition is null, else only
      // increase *data_index
      TransitionFlag flag = isolate->bootstrapper()->IsActive()
                                ? OMIT_TRANSITION
                                : INSERT_TRANSITION;
      DirectHandle<FieldType> type;
      if (((details >> 12) & 0xFF) == 0xFF) {
        type = Handle<FieldType>(FieldType::Any(), isolate);
      } else if (((details >> 12) & 0xFF) == 0xFE) {
        Tagged<Map> field_type_map =
            DeserializeMap(isolate, function, data_array, data_index,
                           deserialized_maps, vector);
        if (field_type_map.is_null()) return Map();
        type = FieldType::Class(Handle<Map>(field_type_map, isolate), isolate);
      } else {
        if (((details >> 12) & 0xFF) >= deserialized_maps.size()) {
          return Map();
        }
        Tagged<Map> field_type_map = deserialized_maps[(details >> 12) & 0xFF];
        if (field_type_map.is_null()) return Map();
        type = FieldType::Class(Handle<Map>(field_type_map, isolate), isolate);
      }
      if (i < constructor_number_of_own_descriptors) continue;
      Tagged<Map> maybe_transition =
          TransitionsAccessor(isolate, *transition_map)
              .SearchTransition(*key, PropertyKind::kData, attributes);
      if (!maybe_transition.is_null()) {
        transition_map = Handle<Map>(maybe_transition, isolate);
        Tagged<DescriptorArray> descs = transition_map->instance_descriptors();
        if (details >> 28 >
            descs->GetDetails(InternalIndex(i)).representation().kind()) {
          Tagged<FixedUInt32Array> first_function_data_array =
              Cast<FixedUInt32Array>(function->shared()->feedback_data());
          first_function_data_array->set(
              0, first_function_data_array->get(0) | 1 << 30);
          return Map();
        }
        if (((details & 1) == 0 &&
             descs->GetDetails(InternalIndex(i)).constness() ==
                 PropertyConstness::kConst) ||
            (((details >> 12) & 0xFF) == 0xFF &&
             IsClass(descs->GetFieldType(InternalIndex(i))))) {
          Descriptor d = Descriptor::DataField(
              Handle<Name>(descs->GetKey(InternalIndex(i)), isolate),
              descs->GetFieldIndex(InternalIndex(i)),
              descs->GetDetails(InternalIndex(i)).attributes(),
              ((details & 1) == 0) ? PropertyConstness::kMutable
                                   : PropertyConstness::kConst,
              descs->GetDetails(InternalIndex(i)).representation(),
              Map::WrapFieldType(
                  Handle<FieldType>((((details >> 12) & 0xFF) == 0xFF)
                                        ? FieldType::Any()
                                        : descs->GetFieldType(InternalIndex(i)),
                                    isolate)));
          descs->Replace(InternalIndex(i), &d);
        }
        continue;
      }
      PropertyConstness constness = (details & 1) ? PropertyConstness::kConst
                                                  : PropertyConstness::kMutable;
      Representation::Kind kind =
          static_cast<Representation::Kind>(details >> 28);
      Representation representation = Representation::FromKind(kind);
      MaybeHandle<Map> maybe_map =
          Map::CopyWithField(isolate, transition_map, key, type, attributes,
                             constness, representation, flag);
      if (!maybe_map.ToHandle(&transition_map)) return Map();
    }
  }
  for (int i = static_cast<int>(deserialized_maps.size());
       i < deserialized_maps_index; i++) {
    deserialized_maps.push_back(Map());
  }
  deserialized_maps.push_back(*transition_map);
  return *transition_map;
}

bool SerializePropertyCell(Isolate* isolate, uint32_t** buffer,
                           int* buffer_index, int* buffer_length,
                           Tagged<PropertyCell> property_cell,
                           Tagged<JSFunction> function) {
  if (IsSymbol(property_cell->name())) {
    AppendInt(buffer, buffer_index, buffer_length, 0);
    if (!SerializeSymbol(isolate, buffer, buffer_index, buffer_length,
                         Cast<Symbol>(property_cell->name()))) {
      return false;
    }
  } else {
    DCHECK(IsString(property_cell->name()));
    AppendInt(buffer, buffer_index, buffer_length, 1);
    Tagged<String> property_cell_name = Cast<String>(property_cell->name());
    if (!property_cell_name->IsOneByteRepresentation()) return false;
    AppendString(buffer, buffer_index, buffer_length, property_cell_name);
  }
  AppendInt(buffer, buffer_index, buffer_length,
            Smi::ToInt(property_cell->property_details_raw()));
  Tagged<Object> value = property_cell->value();
  if (IsJSFunction(value)) {
    AppendInt(buffer, buffer_index, buffer_length, 0);
    if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                             Cast<JSFunction>(value), function)) {
      return false;
    }
  } else {
    if (value == GlobalObject(isolate, function, "console")) {
      AppendInt(buffer, buffer_index, buffer_length, 1);
    } else if (value == GlobalObject(isolate, function, "Math")) {
      AppendInt(buffer, buffer_index, buffer_length, 2);
    } else if (value == GlobalObject(isolate, function, "Reflect")) {
      AppendInt(buffer, buffer_index, buffer_length, 3);
    } else if (value == GlobalObject(isolate, function, "JSON")) {
      AppendInt(buffer, buffer_index, buffer_length, 4);
    } else if (value == GlobalObject(isolate, function, "Statistics")) {
      AppendInt(buffer, buffer_index, buffer_length, 5);
    } else if (value == GlobalObject(isolate, function, "Infinity")) {
      AppendInt(buffer, buffer_index, buffer_length, 6);
    } else {
      return false;
    }
  }
  return true;
}

Tagged<PropertyCell> DeserializePropertyCell(Isolate* isolate,
                                             Tagged<JSFunction> function,
                                             Tagged<FixedUInt32Array> array,
                                             int* data_index) {
  int name_type = array->get((*data_index)++);
  Handle<Name> name;
  if (name_type == 0) {
    name = DeserializeSymbol(isolate, array, data_index);
    if (*name == *isolate->factory()->uninitialized_symbol()) {
      return PropertyCell();
    }
  } else {
    int str_length = array->get((*data_index)++);
    int str_length_with_padding =
        str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
    char* str_char = new char[str_length_with_padding];
    for (int i = 0; i < str_length_with_padding / 4; i++) {
      *reinterpret_cast<uint32_t*>(str_char + i * 4) =
          array->get((*data_index)++);
    }
    name = isolate->factory()->InternalizeString(str_char);
  }
  PropertyDetails details(Smi::FromInt(array->get((*data_index)++)));
  uint32_t value_type = array->get((*data_index)++);
  Tagged<Object> value;
  if (value_type == 0) {
    uint32_t function_data = array->get((*data_index)++);
    Tagged<JSFunction> value_function =
        DeserializeJSFunction(isolate, function, function_data, array);
    if (value_function.is_null()) return PropertyCell();
    value = value_function;
  } else if (value_type == 1) {
    value = GlobalObject(isolate, function, "console");
  } else if (value_type == 2) {
    value = GlobalObject(isolate, function, "Math");
  } else if (value_type == 3) {
    value = GlobalObject(isolate, function, "Reflect");
  } else if (value_type == 4) {
    value = GlobalObject(isolate, function, "JSON");
  } else if (value_type == 5) {
    value = GlobalObject(isolate, function, "Statistics");
  } else if (value_type == 6) {
    value = GlobalObject(isolate, function, "Infinity");
  } else {
    UNREACHABLE();
  }
  return *isolate->factory()->NewPropertyCell(name, details,
                                              Handle<Object>(value, isolate));
}

bool SerializeFunctionTemplateInfo(uint32_t** buffer, int* buffer_index,
                                   int* buffer_length,
                                   Tagged<FunctionTemplateInfo> info) {
  if (!IsFunctionTemplateInfo(info->signature())) return false;
  Tagged<FunctionTemplateInfo> signature =
      Cast<FunctionTemplateInfo>(info->signature());
  if (signature->serial_number() < 0) return false;
  if (!IsFunctionTemplateRareData(signature->rare_data(kAcquireLoad))) {
    return false;
  }
  Tagged<FunctionTemplateRareData> rare_data =
      Cast<FunctionTemplateRareData>(signature->rare_data(kAcquireLoad));
  if (!IsObjectTemplateInfo(rare_data->prototype_template())) return false;
  Tagged<ObjectTemplateInfo> prototype_template =
      Cast<ObjectTemplateInfo>(rare_data->prototype_template());
  if (!IsArrayList(prototype_template->property_list())) return false;
  Tagged<ArrayList> property_list =
      Cast<ArrayList>(prototype_template->property_list());
  for (int i = 0, length = property_list->length(); i < length; i++) {
    if (property_list->get(i) == info) {
      AppendInt(buffer, buffer_index, buffer_length,
                signature->serial_number() << 16 | i);
      return true;
    }
  }
  return false;
}

Tagged<FunctionTemplateInfo> DeserializeFunctionTemplateInfo(
    Isolate* isolate, Tagged<FixedUInt32Array> data_array, int* data_index) {
  int data = data_array->get((*data_index)++);
  Handle<FunctionTemplateInfo> signature;
  if (TemplateInfo::ProbeFunctionTemplatesCache<FunctionTemplateInfo>(
          isolate, isolate->native_context(), data >> 16,
          TemplateInfo::CachingMode::kLimited)
          .ToHandle(&signature)) {
    if (!IsFunctionTemplateRareData(signature->rare_data(kAcquireLoad))) {
      return FunctionTemplateInfo();
    }
    Tagged<FunctionTemplateRareData> rare_data =
        Cast<FunctionTemplateRareData>(signature->rare_data(kAcquireLoad));
    if (!IsObjectTemplateInfo(rare_data->prototype_template())) {
      return FunctionTemplateInfo();
    }
    Tagged<ObjectTemplateInfo> prototype_template =
        Cast<ObjectTemplateInfo>(rare_data->prototype_template());
    if (!IsArrayList(prototype_template->property_list())) {
      return FunctionTemplateInfo();
    }
    Tagged<ArrayList> property_list =
        Cast<ArrayList>(prototype_template->property_list());
    if (!IsFunctionTemplateInfo(property_list->get(data & 0xFFFF))) {
      return FunctionTemplateInfo();
    }
    return Cast<FunctionTemplateInfo>(property_list->get(data & 0xFFFF));
  }
  return FunctionTemplateInfo();
}

bool SerializeLoadHandler(Isolate* isolate, uint32_t** buffer,
                          int* buffer_index, int* buffer_length,
                          Tagged<LoadHandler> load_handler,
                          Tagged<JSFunction> function,
                          base::SmallVector<Tagged<Map>, 8>& serialized_maps,
                          base::SmallVector<int, 8>& serialized_maps_index) {
  if (!IsSmi(load_handler->smi_handler())) return false;
  int data_field_count = load_handler->data_field_count();
  AppendInt(buffer, buffer_index, buffer_length, data_field_count);
  AppendInt(buffer, buffer_index, buffer_length,
            Smi::ToInt(load_handler->smi_handler()));
  if (data_field_count == 0) return true;
  Tagged<Smi> smi;
  Tagged<HeapObject> data1;
  if (load_handler->data1().ToSmi(&smi)) {
    AppendInt(buffer, buffer_index, buffer_length, 0);
    AppendInt(buffer, buffer_index, buffer_length, smi.value());
  } else if (load_handler->data1().GetHeapObjectIfWeak(&data1)) {
    if (IsJSFunction(data1)) {
      AppendInt(buffer, buffer_index, buffer_length, 1);
      if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                               Cast<JSFunction>(data1), function)) {
        return false;
      }
    } else if (IsPropertyCell(data1)) {
      AppendInt(buffer, buffer_index, buffer_length, 2);
      if (!SerializePropertyCell(isolate, buffer, buffer_index, buffer_length,
                                 Cast<PropertyCell>(data1), function)) {
        return false;
      }
    } else if (data1 == *isolate->factory()->true_value()) {
      AppendInt(buffer, buffer_index, buffer_length, 3);
    } else if (data1 == *isolate->factory()->false_value()) {
      AppendInt(buffer, buffer_index, buffer_length, 4);
    } else if (data1 == *isolate->factory()->undefined_value()) {
      AppendInt(buffer, buffer_index, buffer_length, 5);
    } else if (IsMap(data1)) {
      AppendInt(buffer, buffer_index, buffer_length, 6);
      if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                        Cast<Map>(data1), function, serialized_maps,
                        serialized_maps_index, -1, -1)) {
        return false;
      }
    } else if (IsFunctionTemplateInfo(data1)) {
      AppendInt(buffer, buffer_index, buffer_length, 7);
      if (!SerializeFunctionTemplateInfo(buffer, buffer_index, buffer_length,
                                         Cast<FunctionTemplateInfo>(data1))) {
        return false;
      }
    } else {
      return false;
    }
  } else if (load_handler->data1().GetHeapObjectIfStrong(&data1)) {
    if (data1 != *isolate->factory()->null_value()) return false;
    AppendInt(buffer, buffer_index, buffer_length, 8);
  } else {
    return false;
  }
  if (data_field_count == 1) return true;
  Tagged<HeapObject> data2;
  if (!load_handler->data2().GetHeapObjectIfWeak(&data2)) return false;
  if (data2 != function->native_context()) return false;
  if (data_field_count == 2) return true;
  return false;
}

Tagged<HeapObject> DeserializeLoadHandler(
    Isolate* isolate, Tagged<JSFunction> function, Tagged<Map> map,
    Tagged<FixedUInt32Array> data_array, int* data_index,
    base::SmallVector<Tagged<Map>, 8>& deserialized_maps,
    Tagged<FeedbackVector> vector) {
  int data_field_count = data_array->get((*data_index)++);
  Tagged<Smi> smi_handler = Smi::FromInt(data_array->get((*data_index)++));
  Handle<LoadHandler> handler =
      isolate->factory()->NewLoadHandler(data_field_count);
  handler->set_smi_handler(smi_handler);
  handler->set_validity_cell(*Map::GetOrCreatePrototypeChainValidityCell(
      Handle<Map>(map, isolate), isolate));
  if (data_field_count == 0) return *handler;
  int data1_type = data_array->get((*data_index)++);
  if (data1_type == 0) {
    handler->set_data1(Smi::FromInt(data_array->get((*data_index)++)));
  } else if (data1_type == 1) {
    uint32_t function_data = data_array->get((*data_index)++);
    Tagged<JSFunction> data1;
    data1 = DeserializeJSFunction(isolate, function, function_data, data_array);
    if (data1.is_null()) return HeapObject();
    handler->set_data1(MakeWeak(data1));
  } else if (data1_type == 2) {
    Tagged<PropertyCell> data1 =
        DeserializePropertyCell(isolate, function, data_array, data_index);
    if (data1.is_null()) return HeapObject();
    handler->set_data1(MakeWeak(data1));
  } else if (data1_type == 3) {
    handler->set_data1(MakeWeak(*isolate->factory()->true_value()));
  } else if (data1_type == 4) {
    handler->set_data1(MakeWeak(*isolate->factory()->false_value()));
  } else if (data1_type == 5) {
    handler->set_data1(MakeWeak(*isolate->factory()->undefined_value()));
  } else if (data1_type == 6) {
    Tagged<Map> data1 = DeserializeMap(isolate, function, data_array,
                                       data_index, deserialized_maps, vector);
    if (data1.is_null()) return HeapObject();
    handler->set_data1(MakeWeak(data1));
  } else if (data1_type == 7) {
    Tagged<FunctionTemplateInfo> data1 =
        DeserializeFunctionTemplateInfo(isolate, data_array, data_index);
    if (data1.is_null()) return HeapObject();
    handler->set_data1(MakeWeak(data1));
  } else if (data1_type == 8) {
    handler->set_data1(MakeStrong(*isolate->factory()->null_value()));
  } else {
    return HeapObject();
  }
  if (data_field_count == 1) return *handler;
  handler->set_data2(MakeWeak(function->native_context()));
  if (data_field_count == 2) return *handler;
  return HeapObject();
}

bool SerializeStoreHandler(Isolate* isolate, uint32_t** buffer,
                           int* buffer_index, int* buffer_length,
                           Tagged<StoreHandler> store_handler,
                           Tagged<JSFunction> function,
                           base::SmallVector<Tagged<Map>, 8>& serialized_maps,
                           base::SmallVector<int, 8>& serialized_maps_index) {
  int data_field_count = store_handler->data_field_count();
  if (IsSmi(store_handler->smi_handler())) {
    AppendInt(buffer, buffer_index, buffer_length, data_field_count);
    AppendInt(buffer, buffer_index, buffer_length,
              Cast<Smi>(store_handler->smi_handler()).value());
  } else if (IsCode(store_handler->smi_handler())) {
    Tagged<Code> code = Cast<Code>(store_handler->smi_handler());
    if (!code->is_builtin()) return false;
    AppendInt(buffer, buffer_index, buffer_length, 1 << 12 | data_field_count);
    AppendInt(buffer, buffer_index, buffer_length,
              static_cast<int>(code->builtin_id()));
  }
  if (data_field_count == 0) return true;
  Tagged<HeapObject> data1;
  if (!store_handler->data1().GetHeapObjectIfWeak(&data1)) return false;
  if (IsMap(data1)) {
    AppendInt(buffer, buffer_index, buffer_length, 0);
    if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                      Cast<Map>(data1), function, serialized_maps,
                      serialized_maps_index, -1, -1)) {
      return false;
    }
  } else if (IsFunctionTemplateInfo(data1)) {
    AppendInt(buffer, buffer_index, buffer_length, 1);
    if (!SerializeFunctionTemplateInfo(buffer, buffer_index, buffer_length,
                                       Cast<FunctionTemplateInfo>(data1))) {
      return false;
    }
  } else {
    return false;
  }
  if (data_field_count == 1) return true;
  Tagged<HeapObject> data2;
  if (!store_handler->data2().GetHeapObjectIfWeak(&data2)) return false;
  if (data2 != function->native_context()) return false;
  if (data_field_count == 2) return true;
  return false;
}

Tagged<HeapObject> DeserializeStoreHandler(
    Isolate* isolate, Tagged<JSFunction> function, Tagged<Map> map,
    Tagged<FixedUInt32Array> data_array, int* data_index,
    base::SmallVector<Tagged<Map>, 8>& deserialized_maps,
    Tagged<FeedbackVector> vector) {
  uint32_t first_data = data_array->get((*data_index)++);
  int type = (first_data >> 12) & 0xFFF;
  int data_field_count = first_data & 0xFFF;
  Handle<StoreHandler> handler =
      isolate->factory()->NewStoreHandler(data_field_count);
  handler->set_validity_cell(*Map::GetOrCreatePrototypeChainValidityCell(
      Handle<Map>(map, isolate), isolate));
  if (type == 0) {
    handler->set_smi_handler(Smi::FromInt(data_array->get((*data_index)++)));
  } else {
    handler->set_smi_handler(isolate->builtins()->code(
        static_cast<Builtin>(data_array->get((*data_index)++))));
  }
  if (data_field_count == 0) return *handler;
  uint32_t data1_type = data_array->get((*data_index)++);
  Tagged<HeapObject> data1;
  if (data1_type == 0) {
    data1 = DeserializeMap(isolate, function, data_array, data_index,
                           deserialized_maps, vector);
  } else {
    data1 = DeserializeFunctionTemplateInfo(isolate, data_array, data_index);
  }
  if (data1.is_null()) return HeapObject();
  handler->set_data1(MakeWeak(data1));
  if (data_field_count == 1) return *handler;
  handler->set_data2(MakeWeak(function->native_context()));
  if (data_field_count == 2) return *handler;
  return HeapObject();
}

bool SerializeWeakFixedArray(Isolate* isolate, uint32_t** buffer,
                             int* buffer_index, int* buffer_length,
                             Tagged<WeakFixedArray> array,
                             Tagged<JSFunction> function,
                             base::SmallVector<Tagged<Map>, 8>& serialized_maps,
                             base::SmallVector<int, 8>& serialized_maps_index,
                             int slot_index) {
  int array_length = array->length();
  AppendInt(buffer, buffer_index, buffer_length, array_length);
  for (int i = 0; i < array_length; i++) {
    Tagged<MaybeObject> maybe_object = array->get(i);
    Tagged<Smi> smi;
    Tagged<HeapObject> heap_object;
    if (maybe_object.IsCleared()) {
      AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFFFF);
    } else if (maybe_object.ToSmi(&smi)) {
      AppendInt(buffer, buffer_index, buffer_length, smi.value());
    } else if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
      if (IsMap(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 1 << 24);
        if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                          Cast<Map>(heap_object), function, serialized_maps,
                          serialized_maps_index, slot_index, i + 2)) {
          return false;
        }
      } else {
        return false;
      }
    } else if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
      if (IsCode(heap_object)) {
        Tagged<Code> code = Cast<Code>(heap_object);
        if (!code->is_builtin()) return false;
        AppendInt(
            buffer, buffer_index, buffer_length,
            1 << 31 | 5 << 24 | static_cast<uint32_t>(code->builtin_id()));
      } else if (IsLoadHandler(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 21 << 24);
        if (!SerializeLoadHandler(isolate, buffer, buffer_index, buffer_length,
                                  Cast<LoadHandler>(heap_object), function,
                                  serialized_maps, serialized_maps_index)) {
          return false;
        }
      } else if (IsStoreHandler(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 22 << 24);
        if (!SerializeStoreHandler(isolate, buffer, buffer_index, buffer_length,
                                   Cast<StoreHandler>(heap_object), function,
                                   serialized_maps, serialized_maps_index)) {
          return false;
        }
      } else {
        return false;
      }
    } else {
      return false;
    }
  }
  return true;
}

Tagged<WeakFixedArray> DeserializeWeakFixedArray(
    Isolate* isolate, Tagged<JSFunction> function, uint32_t slot_data,
    Tagged<FixedUInt32Array> data_array, int* data_index,
    base::SmallVector<Tagged<Map>, 8>& deserialized_maps,
    Tagged<FeedbackVector> vector) {
  int array_length = data_array->get((*data_index)++);
  Handle<WeakFixedArray> array =
      isolate->factory()->NewWeakFixedArray(array_length, AllocationType::kOld);
  Tagged<Map> map;
  for (int i = 0; i < array_length; i++) {
    uint32_t tmp_data = data_array->get((*data_index)++);
    if (tmp_data == 0xFFFFFFFF) {  // Cleared
      array->set(i, ClearedValue(isolate));
    } else if (tmp_data >> 31 == 0) {
      array->set(i, Smi::FromInt(tmp_data));
    } else if (((tmp_data >> 24) & 0x7F) == 1) {  // Map
      map = DeserializeMap(isolate, function, data_array, data_index,
                           deserialized_maps, vector);
      if (map.is_null()) return *isolate->factory()->empty_weak_fixed_array();
      array->set(i, MakeWeak(map));
    } else if (((tmp_data >> 24) & 0x7F) == 5) {  // Code
      array->set(i, MakeStrong(isolate->builtins()->code(
                        static_cast<Builtin>(tmp_data & 0xFFFFFF))));
    } else if (((tmp_data >> 24) & 0x7F) == 21) {  // LoadHandler
      Tagged<HeapObject> load_handler =
          DeserializeLoadHandler(isolate, function, map, data_array, data_index,
                                 deserialized_maps, vector);
      if (load_handler.is_null()) {
        return *isolate->factory()->empty_weak_fixed_array();
      }
      array->set(i, MakeStrong(load_handler));
    } else if (((tmp_data >> 24) & 0x7F) == 22) {  // StoreHandler
      Tagged<HeapObject> store_handler =
          DeserializeStoreHandler(isolate, function, map, data_array,
                                  data_index, deserialized_maps, vector);
      if (store_handler.is_null()) {
        return *isolate->factory()->empty_weak_fixed_array();
      }
      array->set(i, MakeStrong(store_handler));
    } else {
      return *isolate->factory()->empty_weak_fixed_array();
    }
  }
  return *array;
}

bool SerializeFeedbackVector(Isolate* isolate, uint32_t** buffer,
                             int* buffer_index, int* buffer_length,
                             Tagged<FeedbackVector> vector,
                             Tagged<JSFunction> function, int instruction_size,
                             int osr_offset) {
  Tagged<SharedFunctionInfo> shared = vector->shared_function_info();
  if (shared->feedback_data() != *isolate->factory()->undefined_value()) {
    Tagged<FixedUInt32Array> existed_array =
        Cast<FixedUInt32Array>(shared->feedback_data());
    (*buffer)[0] = existed_array->get(0);
    (*buffer)[1] =
        (vector->parent_feedback_cell()->map() ==
                 ReadOnlyRoots(isolate).many_closures_cell_map()
             ? 1
             : 0)
            << 31 |
        static_cast<uint32_t>(vector->smi_elements_to_non_smi_elements_state())
            << 29 |
        (existed_array->get(1) & 0x1C000000) |
        (instruction_size ? instruction_size
                          : existed_array->get(1) & 0x3FFFFFF);
    (*buffer)[2] = existed_array->get(2);
    if (!instruction_size) {
      int inlined_functions_size = existed_array->get(3) * 2 + 1;
      for (int i = 0; i < inlined_functions_size; i++) {
        (*buffer)[3 + i] = existed_array->get(3 + i);
      }
      *buffer_index = 3 + inlined_functions_size;
    } else {
      (*buffer)[0] += 1 << 8;
    }
  } else {
    (*buffer)[0] = 0;
    (*buffer)[1] =
        (vector->parent_feedback_cell()->map() ==
                 ReadOnlyRoots(isolate).many_closures_cell_map()
             ? 1
             : 0)
            << 31 |
        static_cast<uint32_t>(vector->smi_elements_to_non_smi_elements_state())
            << 29 |
        instruction_size;
    (*buffer)[2] = osr_offset;
    if (!instruction_size) {
      (*buffer)[3] = 0;
      *buffer_index = 4;
    }
  }
  base::SmallVector<Tagged<Map>, 8> serialized_maps;
  base::SmallVector<int, 8> serialized_maps_index;
  AppendInt(buffer, buffer_index, buffer_length, vector->invocation_count());
  interpreter::BytecodeArrayIterator iterator(handle(
      vector->shared_function_info()->GetBytecodeArray(isolate), isolate));
  FeedbackMetadataIterator iter(vector->metadata());
  while (iter.HasNext()) {
    FeedbackSlot slot = iter.Next();
    Tagged<MaybeObject> maybe_object = vector->Get(slot);
    Tagged<Smi> smi;
    Tagged<HeapObject> heap_object;
    int start_index = *buffer_index;
    if (iter.entry_size() == 2) {
      if (maybe_object.IsCleared()) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 0 << 24);
        continue;
      }
      FeedbackSlot slot_extra = slot.WithOffset(1);
      Tagged<MaybeObject> maybe_object_extra = vector->Get(slot_extra);
      if (maybe_object.ToSmi(&smi)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 1 << 24);
        AppendInt(buffer, buffer_index, buffer_length, smi.value());
        if (!maybe_object_extra.GetHeapObjectIfStrong(&heap_object) ||
            heap_object != *isolate->factory()->uninitialized_symbol()) {
          return false;
        }
      } else if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
        if (IsMap(heap_object)) {
          size_t init_serialized_maps_size = serialized_maps.size();
          Tagged<Map> map = Cast<Map>(heap_object);
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 2 << 24);
          if (!SerializeMap(isolate, buffer, buffer_index, buffer_length, map,
                            function, serialized_maps, serialized_maps_index,
                            slot.ToInt(), 0)) {
            (*buffer)[0] |= 1 << 31;
            if (vector != function->feedback_vector()) {
              Tagged<FixedUInt32Array> data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              data_array->set(0, data_array->get(0) | (1 << 31));
            }
            (*buffer)[start_index] |= 1 << 23;
            if (*buffer_index - start_index == 1) {
              (*buffer)[start_index + 1] = 0xFFFFFFF;
            }
            *buffer_index = start_index + 2;
            size_t serialized_maps_size = serialized_maps.size();
            if (serialized_maps_size > init_serialized_maps_size) {
              serialized_maps.pop_back(serialized_maps_size -
                                       init_serialized_maps_size);
              serialized_maps_index.pop_back(serialized_maps_size -
                                             init_serialized_maps_size);
            }
            continue;
          }
          if (maybe_object_extra.ToSmi(&smi)) {
            AppendInt(buffer, buffer_index, buffer_length, smi.value());
          } else if (maybe_object_extra.GetHeapObjectIfWeak(&heap_object)) {
            if (IsMap(heap_object)) {
              AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 1 << 24);
              if (!SerializeMap(isolate, buffer, buffer_index, buffer_length,
                                Cast<Map>(heap_object), function,
                                serialized_maps, serialized_maps_index,
                                slot.ToInt(), 1)) {
                (*buffer)[0] |= 1 << 31;
                if (vector != function->feedback_vector()) {
                  Tagged<FixedUInt32Array> data_array = Cast<FixedUInt32Array>(
                      function->shared()->feedback_data());
                  data_array->set(0, data_array->get(0) | (1 << 31));
                }
                (*buffer)[start_index] |= 1 << 23;
                *buffer_index = start_index + 2;
                size_t serialized_maps_size = serialized_maps.size();
                if (serialized_maps_size > init_serialized_maps_size) {
                  serialized_maps.pop_back(serialized_maps_size -
                                           init_serialized_maps_size);
                  serialized_maps_index.pop_back(serialized_maps_size -
                                                 init_serialized_maps_size);
                }
                continue;
              }
            } else if (IsAccessorPair(heap_object)) {
              AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 2 << 24);
              if (!SerializeAccessorPair(
                      isolate, buffer, buffer_index, buffer_length,
                      Cast<AccessorPair>(heap_object), function)) {
                return false;
              }
            } else {
              return false;
            }
          } else if (maybe_object_extra.GetHeapObjectIfStrong(&heap_object)) {
            if (IsCode(heap_object)) {
              if (!Cast<Code>(heap_object)->is_builtin()) return false;
              AppendInt(buffer, buffer_index, buffer_length,
                        1 << 31 | 5 << 24 |
                            static_cast<int32_t>(
                                Cast<Code>(heap_object)->builtin_id()));
            } else if (IsLoadHandler(heap_object)) {
              AppendInt(buffer, buffer_index, buffer_length,
                        1 << 31 | 21 << 24);
              if (!SerializeLoadHandler(
                      isolate, buffer, buffer_index, buffer_length,
                      Cast<LoadHandler>(heap_object), function, serialized_maps,
                      serialized_maps_index)) {
                (*buffer)[0] |= 1 << 31;
                if (vector != function->feedback_vector()) {
                  Tagged<FixedUInt32Array> data_array = Cast<FixedUInt32Array>(
                      function->shared()->feedback_data());
                  data_array->set(0, data_array->get(0) | (1 << 31));
                }
                (*buffer)[start_index] |= 1 << 23;
                *buffer_index = start_index + 2;
                size_t serialized_maps_size = serialized_maps.size();
                if (serialized_maps_size > init_serialized_maps_size) {
                  serialized_maps.pop_back(serialized_maps_size -
                                           init_serialized_maps_size);
                  serialized_maps_index.pop_back(serialized_maps_size -
                                                 init_serialized_maps_size);
                }
                continue;
              }
            } else if (IsStoreHandler(heap_object)) {
              AppendInt(buffer, buffer_index, buffer_length,
                        1 << 31 | 22 << 24);
              if (!SerializeStoreHandler(
                      isolate, buffer, buffer_index, buffer_length,
                      Cast<StoreHandler>(heap_object), function,
                      serialized_maps, serialized_maps_index)) {
                (*buffer)[0] |= 1 << 31;
                if (vector != function->feedback_vector()) {
                  Tagged<FixedUInt32Array> data_array = Cast<FixedUInt32Array>(
                      function->shared()->feedback_data());
                  data_array->set(0, data_array->get(0) | (1 << 31));
                }
                (*buffer)[start_index] |= 1 << 23;
                *buffer_index = start_index + 2;
                size_t serialized_maps_size = serialized_maps.size();
                if (serialized_maps_size > init_serialized_maps_size) {
                  serialized_maps.pop_back(serialized_maps_size -
                                           init_serialized_maps_size);
                  serialized_maps_index.pop_back(serialized_maps_size -
                                                 init_serialized_maps_size);
                }
                continue;
              }
            } else {
              return false;
            }
          } else {
            return false;
          }
          (*buffer)[start_index] |= *buffer_index - start_index;
        } else if (IsJSFunction(heap_object)) {
          Tagged<JSFunction> callee = Cast<JSFunction>(heap_object);
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 3 << 24);
          if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                                   callee, function, true)) {
            (*buffer)[0] |= 1 << 31;
            if (vector != function->feedback_vector()) {
              Tagged<FixedUInt32Array> data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              data_array->set(0, data_array->get(0) | (1 << 31));
            }
            (*buffer)[start_index] |= 1 << 23;
            *buffer_index = start_index + 1;
            continue;
          }
          if (!maybe_object_extra.ToSmi(&smi)) return false;
          AppendInt(buffer, buffer_index, buffer_length, smi.value());
          (*buffer)[start_index] |= *buffer_index - start_index;
        } else if (IsPropertyCell(heap_object)) {
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 4 << 24);
          if (!SerializePropertyCell(
                  isolate, buffer, buffer_index, buffer_length,
                  Cast<PropertyCell>(heap_object), function)) {
            (*buffer)[0] |= 1 << 31;
            if (vector != function->feedback_vector()) {
              Tagged<FixedUInt32Array> data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              data_array->set(0, data_array->get(0) | (1 << 31));
            }
            (*buffer)[start_index] |= 1 << 23;
            *buffer_index = start_index + 1;
            continue;
          }
          if (maybe_object_extra.ToSmi(&smi)) {
            AppendInt(buffer, buffer_index, buffer_length, smi.value());
          } else if (maybe_object_extra.GetHeapObjectIfStrong(&heap_object)) {
            if (heap_object != *isolate->factory()->uninitialized_symbol()) {
              return false;
            }
            AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 16 << 24);
          }
          (*buffer)[start_index] |= *buffer_index - start_index;
        } else if (IsFeedbackCell(heap_object)) {
          if (!maybe_object_extra.ToSmi(&smi)) return false;
          Tagged<FeedbackCell> cell = Cast<FeedbackCell>(heap_object);
          AppendInt(buffer, buffer_index, buffer_length,
                    1 << 31 | 5 << 24 |
                        (cell->map() ==
                                 ReadOnlyRoots(isolate).many_closures_cell_map()
                             ? 1
                             : 0)
                            << 22);
          if (!IsFeedbackVector(cell->value())) {
            (*buffer)[0] |= 1 << 31;
            if (vector != function->feedback_vector()) {
              Tagged<FixedUInt32Array> data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              data_array->set(0, data_array->get(0) | (1 << 31));
            }
            (*buffer)[start_index] |= 1 << 23;
            *buffer_index = start_index + 1;
            continue;
          }
          Tagged<SharedFunctionInfo> cell_shared =
              Cast<FeedbackVector>(cell->value())->shared_function_info();
          if (!IsScript(cell_shared->script())) return false;
          int script_id = Cast<Script>(cell_shared->script())->id();
          int function_literal_id =
              cell_shared->function_literal_id(kRelaxedLoad);
          AppendInt(
              buffer, buffer_index, buffer_length,
              (cell->map() == ReadOnlyRoots(isolate).many_closures_cell_map()
                   ? 1
                   : 0)
                      << 24 |
                  script_id << 12 | function_literal_id);
          AppendInt(buffer, buffer_index, buffer_length, smi.value());
          (*buffer)[start_index] |= *buffer_index - start_index;
        } else {
          (*buffer)[0] |= 1 << 31;
          if (vector != function->feedback_vector()) {
            Tagged<FixedUInt32Array> data_array =
                Cast<FixedUInt32Array>(function->shared()->feedback_data());
            data_array->set(0, data_array->get(0) | (1 << 31));
          }
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 15 << 24);
        }
      } else if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
        if (heap_object == *isolate->factory()->uninitialized_symbol()) {
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 16 << 24);
        } else if (heap_object == ReadOnlyRoots(isolate).megamorphic_symbol()) {
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 17 << 24);
          if (!maybe_object_extra.ToSmi(&smi)) return false;
          AppendInt(buffer, buffer_index, buffer_length, smi.value());
        } else if (IsWeakFixedArray(heap_object)) {
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 18 << 24);
          bool is_cleared = maybe_object_extra.IsCleared();
          Tagged<HeapObject> heap_object_extra;
          if (!is_cleared) {
            if (!maybe_object_extra.GetHeapObjectIfStrong(&heap_object_extra) ||
                heap_object_extra !=
                    *isolate->factory()->uninitialized_symbol()) {
              return false;
            }
          }
          size_t init_serialized_maps_size = serialized_maps.size();
          if (!SerializeWeakFixedArray(
                  isolate, buffer, buffer_index, buffer_length,
                  Cast<WeakFixedArray>(heap_object), function, serialized_maps,
                  serialized_maps_index,
                  function->shared() == vector->shared_function_info()
                      ? slot.ToInt()
                      : -1)) {
            (*buffer)[0] |= 1 << 31;
            if (vector != function->feedback_vector()) {
              Tagged<FixedUInt32Array> data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              data_array->set(0, data_array->get(0) | (1 << 31));
            }
            (*buffer)[start_index] |= 1 << 23;
            *buffer_index = start_index + 2;
            size_t serialized_maps_size = serialized_maps.size();
            if (serialized_maps_size > init_serialized_maps_size) {
              serialized_maps.pop_back(serialized_maps_size -
                                       init_serialized_maps_size);
              serialized_maps_index.pop_back(serialized_maps_size -
                                             init_serialized_maps_size);
            }
            continue;
          }
          AppendInt(buffer, buffer_index, buffer_length, is_cleared);
          (*buffer)[start_index] |= *buffer_index - start_index;
        } else if (IsName(heap_object)) {
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 19 << 24);
          if (IsString(heap_object)) {
            AppendInt(buffer, buffer_index, buffer_length, 0);
            Tagged<String> str_obj = Cast<String>(heap_object);
            if (!str_obj->IsOneByteRepresentation()) return false;
            AppendString(buffer, buffer_index, buffer_length, str_obj);
          } else {
            AppendInt(buffer, buffer_index, buffer_length, 1);
            if (!SerializeSymbol(isolate, buffer, buffer_index, buffer_length,
                                 Cast<Symbol>(heap_object))) {
              return false;
            }
          }
          if (!maybe_object_extra.GetHeapObjectIfStrong(&heap_object) ||
              !IsWeakFixedArray(heap_object)) {
            return false;
          }
          size_t serialized_maps_size = serialized_maps.size();
          if (!SerializeWeakFixedArray(
                  isolate, buffer, buffer_index, buffer_length,
                  Cast<WeakFixedArray>(heap_object), function, serialized_maps,
                  serialized_maps_index, slot.ToInt())) {
            (*buffer)[0] |= 1 << 31;
            if (vector != function->feedback_vector()) {
              Tagged<FixedUInt32Array> data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              data_array->set(0, data_array->get(0) | (1 << 31));
            }
            (*buffer)[start_index] |= 1 << 23;
            *buffer_index = start_index + 1;
            size_t new_serialized_maps_size = serialized_maps.size();
            if (new_serialized_maps_size > serialized_maps_size) {
              serialized_maps.pop_back(new_serialized_maps_size -
                                       serialized_maps_size);
              serialized_maps_index.pop_back(new_serialized_maps_size -
                                             serialized_maps_size);
            }
            continue;
          }
          (*buffer)[start_index] |= *buffer_index - start_index;
        } else {
          (*buffer)[0] |= 1 << 31;
          if (vector != function->feedback_vector()) {
            Tagged<FixedUInt32Array> data_array =
                Cast<FixedUInt32Array>(function->shared()->feedback_data());
            data_array->set(0, data_array->get(0) | (1 << 31));
          }
          AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 31 << 24);
        }
      } else {
        UNREACHABLE();
      }
    } else if (maybe_object.ToSmi(&smi)) {
      AppendInt(buffer, buffer_index, buffer_length, smi.value());
    } else if (maybe_object.IsCleared()) {
      AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 0 << 24);
    } else if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
      if (IsJSFunction(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 2 << 24);
        Tagged<JSFunction> callee = Cast<JSFunction>(heap_object);
        if (!SerializeJSFunction(isolate, buffer, buffer_index, buffer_length,
                                 callee, function)) {
          return false;
        }
        (*buffer)[start_index] |= *buffer_index - start_index;
      } else if (IsCode(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 5 << 24);
      } else if (IsCodeWrapper(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 6 << 24);
      } else {
        return false;
      }
    } else if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
      if (heap_object == *isolate->factory()->uninitialized_symbol()) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 16 << 24);
      } else if (heap_object == ReadOnlyRoots(isolate).megamorphic_symbol()) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 17 << 24);
      } else if (IsAllocationSite(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 20 << 24);
        Tagged<AllocationSite> site = Cast<AllocationSite>(heap_object);
        if (!site->PointsToLiteral()) {
          AppendInt(buffer, buffer_index, buffer_length, 0xFFFFFF);
        } else if (IsJSArray(site->boilerplate())) {
          for (; !iterator.done(); iterator.Advance()) {
            if (iterator.current_bytecode() !=
                interpreter::Bytecode::kCreateArrayLiteral) {
              continue;
            }
            if (iterator.GetImmediateOperand(1) > slot.ToInt()) {
              return false;
            }
            AppendInt(buffer, buffer_index, buffer_length,
                      1 << 23 | iterator.GetImmediateOperand(0) << 12 |
                          iterator.GetImmediateOperand(2));
            break;
          }
          if (iterator.done()) return false;
        } else if (IsJSObject(site->boilerplate())) {
          AppendInt(buffer, buffer_index, buffer_length, 0);
          (*buffer)[0] |= 1 << 31;
          if (vector != function->feedback_vector()) {
            Tagged<FixedUInt32Array> data_array =
                Cast<FixedUInt32Array>(function->shared()->feedback_data());
            data_array->set(0, data_array->get(0) | (1 << 31));
          }
          (*buffer)[start_index] |= 1 << 23;
          *buffer_index = start_index + 1;
          continue;
        } else {
          return false;
        }
        (*buffer)[start_index] |= *buffer_index - start_index;
      } else if (IsRegExpBoilerplateDescription(heap_object)) {
        AppendInt(buffer, buffer_index, buffer_length, 1 << 31 | 21 << 24);
        Tagged<RegExpBoilerplateDescription> regexp =
            Cast<RegExpBoilerplateDescription>(heap_object);
        AppendString(buffer, buffer_index, buffer_length, regexp->source());
        AppendInt(buffer, buffer_index, buffer_length, regexp->flags());
      } else {
        return false;
      }
    } else {
      UNREACHABLE();
    }
  }
  return true;
}

extern void PreInstallObjectAllocationSite(Isolate* isolate,
                                           Handle<HeapObject> maybe_vector,
                                           int literals_index,
                                           Handle<HeapObject> description,
                                           int flags);

extern void PreInstallArrayAllocationSite(Isolate* isolate,
                                          Handle<HeapObject> maybe_vector,
                                          int literals_index,
                                          Handle<HeapObject> description,
                                          int flags);

void ClearInvocationCountAndCallCount(
    Isolate* isolate, Tagged<FeedbackVector> vector,
    base::SmallVector<int, 8>& call_count_slots) {
  vector->set_invocation_count(0);
  for (size_t i = 0, size = call_count_slots.size(); i < size; i++) {
    FeedbackSlot slot(call_count_slots[i]);
    FeedbackNexus nexus(isolate, vector, slot);
    nexus.SetFeedback(nexus.GetFeedback(), UPDATE_WRITE_BARRIER,
                      Smi::FromInt(0));
  }
}

bool DeserializeFeedbackVector(Isolate* isolate, Tagged<FeedbackVector> vector,
                               Tagged<JSFunction> function) {
  if (vector->shared_function_info()->feedback_data() ==
      *isolate->factory()->undefined_value()) {
    return false;
  }
  Tagged<FixedUInt32Array> data_array =
      Cast<FixedUInt32Array>(vector->shared_function_info()->feedback_data());
  int data_index = 4 + data_array->get(3) * 2;
  SmiElementsToNonSmiElementsState smi_elements_to_non_smi_elements_state =
      static_cast<SmiElementsToNonSmiElementsState>((data_array->get(1) >> 29) &
                                                    3);
  vector->set_invocation_count(data_array->get(data_index++));
  base::SmallVector<Tagged<Map>, 8> deserialized_maps;
  base::SmallVector<int, 8> call_count_slots;
  FeedbackMetadataIterator iter(vector->metadata());
  while (iter.HasNext()) {
    FeedbackSlot slot = iter.Next();
    Tagged<MaybeObject> maybe_object = vector->Get(slot);
    Tagged<HeapObject> heap_object;
    FeedbackNexus nexus(isolate, vector, slot);
    uint32_t slot_data = data_array->get(data_index++);
    if (iter.entry_size() == 2) {
      if (((slot_data >> 24) & 0x7F) == 0) {  // Cleared
        continue;
      } else if (((slot_data >> 24) & 0x7F) == 1) {  // Smi
        nexus.SetFeedback(Smi::FromInt(data_array->get(data_index++)),
                          UPDATE_WRITE_BARRIER,
                          *FeedbackVector::UninitializedSentinel(isolate),
                          SKIP_WRITE_BARRIER);
      } else if (((slot_data >> 24) & 0x7F) == 2) {  // Map
        if (maybe_object.GetHeapObjectIfWeak(&heap_object) &&
            IsMap(heap_object)) {
          Tagged<Map> map = Cast<Map>(heap_object);
          uint32_t first_data = data_array->get(data_index++);
          if (((first_data >> 28) & 0xF) != 0 &&
              ((first_data >> 10) & 0x3FF) !=
                  map->instance_descriptors()->number_of_entries()) {
            vector->set_delay_deserialize(false);
            vector->shared_function_info()
                ->set_cached_tiering_decision_by_serialization(
                    CachedTieringDecisionBySerialization::kNormal);
            vector->shared_function_info()->set_feedback_data(
                *isolate->factory()->undefined_value(), kReleaseStore);
            if (function->feedback_vector() != vector) {
              function->feedback_vector()->set_delay_deserialize(false);
              function->shared()->set_cached_tiering_decision_by_serialization(
                  CachedTieringDecisionBySerialization::kNormal);
              function->shared()->set_feedback_data(
                  *isolate->factory()->undefined_value(), kReleaseStore);
            }
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          if ((slot_data >> 23) & 1) {
            if (map ==
                    isolate->native_context()->js_array_packed_elements_map() &&
                smi_elements_to_non_smi_elements_state ==
                    SmiElementsToNonSmiElementsState::kTrue) {
              FeedbackSlot slot_extra = slot.WithOffset(1);
              Tagged<MaybeObject> maybe_object_extra = vector->Get(slot_extra);
              Handle<WeakFixedArray> array =
                  isolate->factory()->NewWeakFixedArray(4,
                                                        AllocationType::kOld);
              array->set(0, MakeWeak(map));
              array->set(1, maybe_object_extra);
              array->set(2, MakeWeak(isolate->native_context()
                                         ->js_array_packed_smi_elements_map()));
              array->set(3, maybe_object_extra);
              nexus.SetFeedback(*array, UPDATE_WRITE_BARRIER,
                                *FeedbackVector::UninitializedSentinel(isolate),
                                SKIP_WRITE_BARRIER);
            }
          } else {
            data_index += (slot_data & 0x7FFFF) - 2;
          }
        } else {
          if ((slot_data >> 23) & 1) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          Tagged<Map> map =
              DeserializeMap(isolate, function, data_array, &data_index,
                             deserialized_maps, vector);
          if (map.is_null()) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          uint32_t tmp_data = data_array->get(data_index++);
          Tagged<MaybeObject> maybe_object_extra;
          if (!(tmp_data >> 31)) {  // Smi
            maybe_object_extra = Smi::FromInt(tmp_data);
          } else if (((tmp_data >> 24) & 0x7F) == 1) {  // Map
            Tagged<Map> extra_map =
                DeserializeMap(isolate, function, data_array, &data_index,
                               deserialized_maps, vector);
            if (extra_map.is_null()) {
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
            maybe_object_extra = MakeWeak(extra_map);
          } else if (((tmp_data >> 24) & 0x7F) == 2) {  // AccessorPair
            Tagged<HeapObject> accessor_pair = DeserializeAccessorPair(
                isolate, function, data_array, &data_index);
            if (accessor_pair.is_null()) {
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
            maybe_object_extra = MakeWeak(accessor_pair);
          } else if (((tmp_data >> 24) & 0x7F) == 5) {  // Code
            int builtin_id = tmp_data & 0xFFFFFF;
            maybe_object_extra = MakeStrong(
                isolate->builtins()->code(static_cast<Builtin>(builtin_id)));
            if (builtin_id ==
                    static_cast<int>(Builtin::kStoreFastElementIC_InBounds) &&
                map == isolate->native_context()
                           ->js_array_packed_double_elements_map() &&
                (smi_elements_to_non_smi_elements_state ==
                     SmiElementsToNonSmiElementsState::kTrue ||
                 smi_elements_to_non_smi_elements_state ==
                     SmiElementsToNonSmiElementsState::kComposited)) {
              Handle<StoreHandler> handler =
                  isolate->factory()->NewStoreHandler(1);
              handler->set_validity_cell(
                  *Map::GetOrCreatePrototypeChainValidityCell(
                      handle(isolate->native_context()
                                 ->js_array_packed_smi_elements_map(),
                             isolate),
                      isolate));
              handler->set_smi_handler(isolate->builtins()->code(
                  Builtin::kElementsTransitionAndStore_InBounds));
              handler->set_data1(
                  MakeWeak(isolate->native_context()
                               ->js_array_packed_double_elements_map()));
              Handle<WeakFixedArray> array =
                  isolate->factory()->NewWeakFixedArray(4,
                                                        AllocationType::kOld);
              array->set(0, MakeWeak(map));
              array->set(1, maybe_object_extra);
              array->set(2, MakeWeak(isolate->native_context()
                                         ->js_array_packed_smi_elements_map()));
              array->set(3, MakeStrong(*handler));
              nexus.SetFeedback(*array, UPDATE_WRITE_BARRIER,
                                *FeedbackVector::UninitializedSentinel(isolate),
                                SKIP_WRITE_BARRIER);
              continue;
            }
          } else if (((tmp_data >> 24) & 0x7F) == 21) {  // LoadHandler
            Tagged<HeapObject> load_handler =
                DeserializeLoadHandler(isolate, function, map, data_array,
                                       &data_index, deserialized_maps, vector);
            if (load_handler.is_null()) {
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
            maybe_object_extra = MakeStrong(load_handler);
          } else if (((tmp_data >> 24) & 0x7F) == 22) {  // StoreHandler
            Tagged<HeapObject> store_handler =
                DeserializeStoreHandler(isolate, function, map, data_array,
                                        &data_index, deserialized_maps, vector);
            if (store_handler.is_null()) {
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
            maybe_object_extra = MakeStrong(store_handler);
          } else {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          if (map ==
              isolate->native_context()->js_array_packed_elements_map()) {
            switch (smi_elements_to_non_smi_elements_state) {
              case SmiElementsToNonSmiElementsState::kTrue:
              case SmiElementsToNonSmiElementsState::kComposited: {
                Tagged<FixedUInt32Array> first_function_data_array =
                    Cast<FixedUInt32Array>(function->shared()->feedback_data());
                first_function_data_array->set(
                    0, first_function_data_array->get(0) | 1 << 30);
                ClearInvocationCountAndCallCount(isolate, vector,
                                                 call_count_slots);
                return false;
              }
              case SmiElementsToNonSmiElementsState::kPending:
              case SmiElementsToNonSmiElementsState::kFalse:
                nexus.SetFeedback(MakeWeak(map), UPDATE_WRITE_BARRIER,
                                  maybe_object_extra);
                break;
            }
          } else {
            nexus.SetFeedback(MakeWeak(map), UPDATE_WRITE_BARRIER,
                              maybe_object_extra);
          }
        }
      } else if (((slot_data >> 24) & 0x7F) == 3) {  // JSFunction
        if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
          if (((slot_data >> 23) & 1) == 0) {
            data_index += (slot_data & 0x7FFFF) - 1;
            FeedbackSlot slot_extra = slot.WithOffset(1);
            vector->SynchronizedSet(
                slot_extra, Smi::FromInt(data_array->get(data_index - 1)),
                UPDATE_WRITE_BARRIER);
          }
        } else {
          if ((slot_data >> 23) & 1) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          uint32_t function_data = data_array->get(data_index++);
          Tagged<JSFunction> callee = DeserializeJSFunction(
              isolate, function, function_data, data_array);
          if (callee.is_null()) {
            Tagged<FixedUInt32Array> first_function_data_array =
                Cast<FixedUInt32Array>(function->shared()->feedback_data());
            first_function_data_array->set(
                0, first_function_data_array->get(0) | 1 << 30);
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          if (vector->deserialized()) {
            data_index++;
          } else {
            if (((function_data >> 28) & 0xF) == 5 &&
                (function_data >> 27) & 1) {
              nexus.SetFeedback(MakeWeak(callee->raw_feedback_cell()),
                                UPDATE_WRITE_BARRIER,
                                Smi::FromInt(data_array->get(data_index++)));
            } else {
              nexus.SetFeedback(MakeWeak(callee), UPDATE_WRITE_BARRIER,
                                Smi::FromInt(data_array->get(data_index++)));
            }
            call_count_slots.push_back(slot.ToInt());
          }
        }
      } else if (((slot_data >> 24) & 0x7F) == 4) {  // PropertyCell
        if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
          if (((slot_data >> 23) & 1) == 0) {
            data_index += (slot_data & 0x7FFFF) - 1;
          }
        } else {
          if ((slot_data >> 23) & 1) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          Tagged<PropertyCell> cell = DeserializePropertyCell(
              isolate, function, data_array, &data_index);
          if (cell.is_null()) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          uint32_t next_data = data_array->get(data_index++);
          if (((next_data >> 24) & 0x7F) == 16) {  // uninitialized_symbol
            nexus.SetFeedback(MakeWeak(cell), UPDATE_WRITE_BARRIER,
                              *isolate->factory()->uninitialized_symbol());
          } else {
            nexus.SetFeedback(MakeWeak(cell), UPDATE_WRITE_BARRIER,
                              Smi::FromInt(next_data));
          }
        }
      } else if (((slot_data >> 24) & 0x7F) == 5) {  // FeedbackCell
        if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
          if (((slot_data >> 23) & 1) == 0) data_index++;
          int smi_value = data_array->get(data_index++);
          FeedbackSlot slot_extra = slot.WithOffset(1);
          if (IsJSFunction(heap_object)) {
            if ((slot_data >> 22) & 1 &&
                Cast<JSFunction>(heap_object)->raw_feedback_cell()->map() ==
                    ReadOnlyRoots(isolate).one_closure_cell_map()) {
              Tagged<FixedUInt32Array> first_function_data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              first_function_data_array->set(
                  0, first_function_data_array->get(0) | 1 << 30);
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
            nexus.SetFeedback(
                MakeWeak(Cast<JSFunction>(heap_object)->raw_feedback_cell()),
                UPDATE_WRITE_BARRIER, Smi::FromInt(smi_value));
          } else {
            vector->SynchronizedSet(slot_extra, Smi::FromInt(smi_value),
                                    UPDATE_WRITE_BARRIER);
          }
        } else if ((slot_data >> 23) & 1) {
          ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
          return false;
        } else {
          uint32_t tmp_data = data_array->get(data_index++);
          bool many_closures_cell_map = (tmp_data >> 24) & 1;
          int script_id = (tmp_data >> 12) & 0xFFF;
          int function_literal_id = tmp_data & 0xFFF;
          Tagged<Object> object =
              function->native_context()->all_closures()->get(script_id);
          if (object == ReadOnlyRoots(isolate).empty_weak_fixed_array() ||
              !IsWeakFixedArray(object)) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          Tagged<WeakFixedArray> closures = Cast<WeakFixedArray>(object);
          DCHECK_LT(function_literal_id, closures->length());
          maybe_object = closures->get(function_literal_id);
          if (maybe_object.IsCleared()) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
            DCHECK_EQ(heap_object, *isolate->factory()->undefined_value());
            Tagged<FixedUInt32Array> first_function_data_array =
                Cast<FixedUInt32Array>(function->shared()->feedback_data());
            first_function_data_array->set(
                0, first_function_data_array->get(0) | 1 << 30);
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          if (!maybe_object.GetHeapObjectIfWeak(&heap_object)) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          DCHECK(IsJSFunction(heap_object));
          if (many_closures_cell_map &&
              Cast<JSFunction>(heap_object)->raw_feedback_cell()->map() !=
                  ReadOnlyRoots(isolate).many_closures_cell_map()) {
            Tagged<FixedUInt32Array> first_function_data_array =
                Cast<FixedUInt32Array>(function->shared()->feedback_data());
            first_function_data_array->set(
                0, first_function_data_array->get(0) | 1 << 30);
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          nexus.SetFeedback(
              MakeWeak(Cast<JSFunction>(heap_object)->raw_feedback_cell()),
              UPDATE_WRITE_BARRIER,
              Smi::FromInt(data_array->get(data_index++)));
        }
      } else if (((slot_data >> 24) & 0x7F) == 15) {  // Other weak HeapObject
        if (!maybe_object.GetHeapObjectIfWeak(&heap_object)) {
          ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
          return false;
        }
      } else if (((slot_data >> 24) & 0x7F) == 16) {  // uninitialized_symbol
        continue;
      } else if (((slot_data >> 24) & 0x7F) == 17) {  // megamorphic_symbol
        uint32_t tmp_data = data_array->get(data_index++);
        nexus.SetFeedback(*FeedbackVector::MegamorphicSentinel(isolate),
                          UPDATE_WRITE_BARRIER, Smi::FromInt(tmp_data));
      } else if (((slot_data >> 24) & 0x7F) == 18) {  // WeakFixedArray
        if ((slot_data >> 23) & 1) {
          if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
            int array_length = data_array->get(data_index++);
            if (!IsWeakFixedArray(heap_object) ||
                Cast<WeakFixedArray>(heap_object)->length() != array_length) {
              Tagged<FixedUInt32Array> first_function_data_array =
                  Cast<FixedUInt32Array>(function->shared()->feedback_data());
              first_function_data_array->set(
                  0, first_function_data_array->get(0) | 1 << 30);
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
          } else {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
        } else {
          Tagged<WeakFixedArray> array = DeserializeWeakFixedArray(
              isolate, function, slot_data, data_array, &data_index,
              deserialized_maps, vector);
          if (array == *isolate->factory()->empty_weak_fixed_array()) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          bool is_cleared = data_array->get(data_index++);
          if (is_cleared) {
            nexus.SetFeedback(array, UPDATE_WRITE_BARRIER,
                              ClearedValue(isolate));
          } else {
            nexus.SetFeedback(array, UPDATE_WRITE_BARRIER,
                              *FeedbackVector::UninitializedSentinel(isolate),
                              SKIP_WRITE_BARRIER);
          }
        }
      } else if (((slot_data >> 24) & 0x7F) == 19) {  // Name
        if (maybe_object.GetHeapObjectIfStrong(&heap_object) &&
            heap_object != *isolate->factory()->uninitialized_symbol()) {
          if (((slot_data >> 23) & 1) == 0) {
            data_index += (slot_data & 0x7FFFF) - 1;
          }
        } else if ((slot_data >> 23) & 1) {
          ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
          return false;
        } else {
          int name_type = data_array->get(data_index++);
          Handle<Name> name;
          if (!name_type) {
            int str_length = data_array->get(data_index++);
            int str_length_with_padding =
                str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
            char* str_char = new char[str_length_with_padding];
            for (int i = 0; i < str_length_with_padding / 4; i++) {
              *reinterpret_cast<uint32_t*>(str_char + i * 4) =
                  data_array->get(data_index++);
            }
            name = isolate->factory()->InternalizeString(str_char);
          } else {
            name = DeserializeSymbol(isolate, data_array, &data_index);
            if (*name == *isolate->factory()->uninitialized_symbol()) {
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
          }
          Tagged<WeakFixedArray> array = DeserializeWeakFixedArray(
              isolate, function, slot_data, data_array, &data_index,
              deserialized_maps, vector);
          if (array == *isolate->factory()->empty_weak_fixed_array()) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          nexus.SetFeedback(MakeStrong(*name), UPDATE_WRITE_BARRIER, array);
        }
      } else if (((slot_data >> 24) & 0x7F) == 31) {  // Other strong HeapObject
        if (!maybe_object.GetHeapObjectIfStrong(&heap_object)) {
          ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
          return false;
        }
      } else {
        ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
        return false;
      }
    } else if (slot_data >> 31) {             // Single slot HeapObject
      if (((slot_data >> 24) & 0x7F) == 0) {  // Cleared
        continue;
      } else if (((slot_data >> 24) & 0x7F) == 2) {  // JSFunction
        if (maybe_object.GetHeapObjectIfWeak(&heap_object)) {
          if (((slot_data >> 23) & 1) == 0) {
            data_index += (slot_data & 0x7FFFF) - 1;
          }
        } else {
          uint32_t function_data = data_array->get(data_index++);
          Tagged<JSFunction> callee = DeserializeJSFunction(
              isolate, function, function_data, data_array);
          if (callee.is_null()) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          }
          nexus.SetFeedback(MakeWeak(callee), UPDATE_WRITE_BARRIER);
        }
      } else if (((slot_data >> 24) & 0x7F) == 5) {  // Code
        continue;
      } else if (((slot_data >> 24) & 0x7F) == 6) {  // CodeWrapper
        continue;
      } else if (((slot_data >> 24) & 0x7F) == 16) {  // uninitialized_symbol
        continue;
      } else if (((slot_data >> 24) & 0x7F) == 17) {  // megamorphic_symbol
        nexus.SetFeedback(*FeedbackVector::MegamorphicSentinel(isolate),
                          UPDATE_WRITE_BARRIER);
      } else if (((slot_data >> 24) & 0x7F) == 20) {  // AllocationSite
        if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
          if (((slot_data >> 23) & 1) == 0) {
            data_index += (slot_data & 0x7FFFF) - 1;
          }
        } else {
          uint32_t allocation_site_data = data_array->get(data_index++);
          if (allocation_site_data == 0) {
            ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
            return false;
          } else if (allocation_site_data == 0xFFFFFF) {
            Handle<AllocationSite> site =
                isolate->factory()->NewAllocationSite(true);
            nexus.SetFeedback(MakeStrong(*site), UPDATE_WRITE_BARRIER);
          } else {
            bool is_js_array = (allocation_site_data >> 23) & 1;
            int constant_pool_index = (allocation_site_data >> 12) & 0x7FF;
            int flags = allocation_site_data & 0xF;
            Tagged<TrustedFixedArray> constant_pool =
                vector->shared_function_info()
                    ->GetBytecodeArray(isolate)
                    ->constant_pool();
            if (is_js_array) {
              if (!IsArrayBoilerplateDescription(
                      constant_pool->get(constant_pool_index))) {
                ClearInvocationCountAndCallCount(isolate, vector,
                                                 call_count_slots);
                return false;
              }
              PreInstallArrayAllocationSite(
                  isolate, handle(vector, isolate), slot.ToInt(),
                  handle(
                      Cast<HeapObject>(constant_pool->get(constant_pool_index)),
                      isolate),
                  flags);
            } else {
              ClearInvocationCountAndCallCount(isolate, vector,
                                               call_count_slots);
              return false;
            }
          }
        }
      } else if (((slot_data >> 24) & 0x7F) ==
                 21) {  // RegExpBoilerplateDescription
        int str_length = data_array->get(data_index++);
        int str_length_with_padding =
            str_length + ((str_length % 4) ? (4 - (str_length % 4)) : 4);
        char* str_char = new char[str_length_with_padding];
        for (int i = 0; i < str_length_with_padding / 4; i++) {
          *reinterpret_cast<uint32_t*>(str_char + i * 4) =
              data_array->get(data_index++);
        }
        Handle<String> pattern =
            isolate->factory()->InternalizeString(str_char);
        int flags = data_array->get(data_index++);
        if (maybe_object.GetHeapObjectIfStrong(&heap_object) &&
            IsRegExpBoilerplateDescription(heap_object)) {
          continue;
        }
        DirectHandle<JSRegExp> regexp_instance;
        if (!JSRegExp::New(isolate, pattern, JSRegExp::Flags(flags))
                 .ToHandle(&regexp_instance)) {
          ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
          return false;
        }
        DirectHandle<RegExpData> data(regexp_instance->data(isolate), isolate);
        DirectHandle<String> source(Cast<String>(regexp_instance->source()),
                                    isolate);
        DirectHandle<RegExpBoilerplateDescription> boilerplate =
            isolate->factory()->NewRegExpBoilerplateDescription(
                data, source,
                Smi::FromInt(static_cast<int>(regexp_instance->flags())));

        nexus.SetFeedback(MakeStrong(*boilerplate), UPDATE_WRITE_BARRIER);
      } else if (((slot_data >> 24) & 0x7F) == 31) {  // Other strong HeapObject
        if (!maybe_object.GetHeapObjectIfStrong(&heap_object)) {
          ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
          return false;
        }
      } else {
        ClearInvocationCountAndCallCount(isolate, vector, call_count_slots);
        return false;
      }
    } else {  // Smi
      nexus.SetFeedback(Smi::FromInt(slot_data));
    }
  }
  vector->set_deserialized(true);
  return true;
}

bool FeedbackVector::Serialize(
    Isolate* isolate, DirectHandle<JSFunction> function,
    OptimizedCompilationInfo::InlinedFunctionList& inlined_functions,
    int instruction_size, int osr_offset) {
  if (v8_flags.allow_natives_syntax) return false;
  int buffer_length = 256;
  uint32_t* buffer = new uint32_t[256];
  int buffer_index = 3,
      inlined_functions_size = static_cast<int>(inlined_functions.size());
  AppendInt(&buffer, &buffer_index, &buffer_length, inlined_functions_size);
  for (int i = 0; i < inlined_functions_size; i++) {
    if (!IsScript(inlined_functions[i].shared_info->script())) {
      delete[] buffer;
      return false;
    }
    AppendInt(&buffer, &buffer_index, &buffer_length,
              Cast<Script>(inlined_functions[i].shared_info->script())->id());
    AppendInt(
        &buffer, &buffer_index, &buffer_length,
        inlined_functions[i].shared_info->function_literal_id(kRelaxedLoad));
  }
  base::SmallVector<Tagged<SharedFunctionInfo>, 8> serialized_functions;
  if (!SerializeFeedbackVector(isolate, &buffer, &buffer_index, &buffer_length,
                               *this, *function, instruction_size,
                               osr_offset)) {
    delete[] buffer;
    return false;
  }
  Handle<FixedUInt32Array> array;
  if (function->shared()->feedback_data() ==
          *isolate->factory()->undefined_value() ||
      Cast<FixedUInt32Array>(function->shared()->feedback_data())->length() <
          buffer_index) {
    array = FixedUInt32Array::New(isolate, buffer_index);
    function->shared()->set_feedback_data(*array, kReleaseStore);
  } else {
    array = handle(Cast<FixedUInt32Array>(function->shared()->feedback_data()),
                   isolate);
  }
  for (int i = 0; i < buffer_index; i++) array->set(i, buffer[i]);
  serialized_functions.push_back(function->shared());
  for (int i = 0; i < inlined_functions_size; i++) {
    size_t j = 0, size = serialized_functions.size();
    for (; j < size; j++) {
      if (*inlined_functions[i].shared_info == serialized_functions[j]) {
        break;
      }
    }
    if (j < size) continue;
    if (!IsScript(inlined_functions[i].shared_info->script())) {
      delete[] buffer;
      return false;
    }
    int script_id =
        Cast<Script>(inlined_functions[i].shared_info->script())->id();
    Tagged<Object> object =
        function->native_context()->all_closures()->get(script_id);
    if (object == ReadOnlyRoots(isolate).empty_weak_fixed_array() ||
        !IsWeakFixedArray(object)) {
      delete[] buffer;
      return false;
    }
    Tagged<WeakFixedArray> closures = Cast<WeakFixedArray>(object);
    int function_literal_id =
        inlined_functions[i].shared_info->function_literal_id(kRelaxedLoad);
    DCHECK_LT(function_literal_id, closures->length());
    Tagged<MaybeObject> maybe_object = closures->get(function_literal_id);
    Tagged<HeapObject> heap_object;
    if (!maybe_object.GetHeapObjectIfWeak(&heap_object) ||
        !IsJSFunction(heap_object)) {
      delete[] buffer;
      return false;
    }
    Tagged<FeedbackVector> inlinee_vector =
        Cast<JSFunction>(heap_object)->feedback_vector();
    if (!SerializeFeedbackVector(isolate, &buffer, &buffer_index,
                                 &buffer_length, inlinee_vector, *function, 0,
                                 -1)) {
      delete[] buffer;
      return false;
    }
    if (inlinee_vector->shared_function_info()->feedback_data() ==
            *isolate->factory()->undefined_value() ||
        Cast<FixedUInt32Array>(
            inlinee_vector->shared_function_info()->feedback_data())
                ->length() < buffer_index) {
      array = FixedUInt32Array::New(isolate, buffer_index);
      inlined_functions[i].shared_info->set_feedback_data(*array,
                                                          kReleaseStore);
    } else {
      array = handle(Cast<FixedUInt32Array>(
                         inlined_functions[i].shared_info->feedback_data()),
                     isolate);
    }
    for (int k = 0; k < buffer_index; k++) array->set(k, buffer[k]);
    serialized_functions.push_back(*inlined_functions[i].shared_info);
  }
  delete[] buffer;
  return true;
}

bool FeedbackVector::Deserialize(Isolate* isolate,
                                 DirectHandle<JSFunction> function) {
  Tagged<FixedUInt32Array> array =
      Cast<FixedUInt32Array>(function->shared()->feedback_data());
  int data_index = 0;
  uint32_t first_data = array->get(0);
  array->set(0, first_data + 1);
  if (length() > 0 && !deserialized()) {
    if (!DeserializeFeedbackVector(isolate, *this, *function)) {
      return false;
    }
  }
  data_index = 3;
  int inlined_functions_size = array->get(data_index++);
  for (int i = 0; i < inlined_functions_size; i++) {
    int script_id = array->get(data_index++);
    Tagged<Object> object =
        function->native_context()->all_closures()->get(script_id);
    if (object == ReadOnlyRoots(isolate).empty_weak_fixed_array() ||
        !IsWeakFixedArray(object)) {
      return false;
    }
    Tagged<WeakFixedArray> closures = Cast<WeakFixedArray>(object);
    int function_literal_id = array->get(data_index++);
    DCHECK_LT(function_literal_id, closures->length());
    Tagged<MaybeObject> maybe_object = closures->get(function_literal_id);
    if (maybe_object.IsCleared()) return false;
    Tagged<HeapObject> heap_object;
    if (maybe_object.GetHeapObjectIfStrong(&heap_object)) {
      DCHECK_EQ(heap_object, *isolate->factory()->undefined_value());
      array->set(0, array->get(0) | 1 << 30);
      return false;
    }
    if (!maybe_object.GetHeapObjectIfWeak(&heap_object)) return false;
    DCHECK(IsJSFunction(heap_object));
    Tagged<JSFunction> inlinee = Cast<JSFunction>(heap_object);
    IsCompiledScope is_compiled_scope;
    if (!inlinee->shared()->HasBytecodeArray()) {
      if (!Compiler::Compile(isolate, Handle<JSFunction>(inlinee, isolate),
                             Compiler::KEEP_EXCEPTION, &is_compiled_scope)) {
        return false;
      }
    } else {
      is_compiled_scope = inlinee->shared()->is_compiled_scope(isolate);
    }
    JSFunction::EnsureFeedbackVector(
        isolate, handle<JSFunction>(inlinee, isolate), &is_compiled_scope);
    if (inlinee->feedback_vector()->deserialized()) continue;
    if (!DeserializeFeedbackVector(isolate, inlinee->feedback_vector(),
                                   *function)) {
      return false;
    }
  }
  int second_data = array->get(1);
  Compiler::CompileOptimized(
      isolate, function, ConcurrencyMode::kConcurrent,
      second_data & 0x8000000 ? CodeKind::TURBOFAN_JS : CodeKind::MAGLEV);
  int third_data = array->get(2);
  if (third_data != -1) {
    Handle<Code> result;
    if (Compiler::CompileOptimizedOSR(
            isolate, function, BytecodeOffset(third_data),
            ConcurrencyMode::kConcurrent,
            second_data & (1 << 28) ? CodeKind::TURBOFAN_JS : CodeKind::MAGLEV)
            .ToHandle(&result)) {
      return false;
    }
  }
  return true;
}

void FeedbackVector::SetOptimizedOsrCode(Isolate* isolate, FeedbackSlot slot,
                                         Tagged<Code> code) {
  DCHECK(CodeKindIsOptimizedJSFunction(code->kind()));
  DCHECK(!slot.IsInvalid());
  auto current = GetOptimizedOsrCode(isolate, {}, slot);
  if (V8_UNLIKELY(current && current.value()->kind() > code->kind())) {
    return;
  }
  Set(slot, MakeWeak(code->wrapper()));
  set_maybe_has_optimized_osr_code(true, code->kind());
}

bool FeedbackVector::osr_tiering_in_progress() {
  return OsrTieringInProgressBit::decode(flags());
}

void FeedbackVector::set_osr_tiering_in_progress(bool osr_in_progress) {
  set_flags(OsrTieringInProgressBit::update(flags(), osr_in_progress));
}

bool FeedbackVector::ClearSlots(Isolate* isolate, ClearBehavior behavior) {
  if (!shared_function_info()->HasFeedbackMetadata()) return false;
  Tagged<MaybeObject> uninitialized_sentinel =
      FeedbackVector::RawUninitializedSentinel(isolate);

  bool feedback_updated = false;
  FeedbackMetadataIterator iter(metadata());
  while (iter.HasNext()) {
    FeedbackSlot slot = iter.Next();

    Tagged<MaybeObject> obj = Get(slot);
    if (obj != uninitialized_sentinel) {
      FeedbackNexus nexus(isolate, *this, slot);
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

MaybeObjectHandle NexusConfig::NewHandle(Tagged<MaybeObject> object) const {
  if (mode() == Mode::MainThread) {
    return handle(object, isolate_);
  }
  DCHECK_EQ(mode(), Mode::BackgroundThread);
  return handle(object, local_heap_);
}

void NexusConfig::SetFeedbackPair(Tagged<FeedbackVector> vector,
                                  FeedbackSlot start_slot,
                                  Tagged<MaybeObject> feedback,
                                  WriteBarrierMode mode,
                                  Tagged<MaybeObject> feedback_extra,
                                  WriteBarrierMode mode_extra) const {
  CHECK(can_write());
  CHECK_GT(vector->length(), start_slot.WithOffset(1).ToInt());
  base::MutexGuard mutex_guard(isolate()->feedback_vector_access());
  vector->Set(start_slot, feedback, mode);
  vector->Set(start_slot.WithOffset(1), feedback_extra, mode_extra);
}

std::pair<Tagged<MaybeObject>, Tagged<MaybeObject>>
NexusConfig::GetFeedbackPair(Tagged<FeedbackVector> vector,
                             FeedbackSlot slot) const {
  base::MutexGuardIf guard(isolate()->feedback_vector_access(),
                           mode() == BackgroundThread);
  Tagged<MaybeObject> feedback = vector->Get(slot);
  Tagged<MaybeObject> feedback_extra = vector->Get(slot.WithOffset(1));
  return std::make_pair(feedback, feedback_extra);
}

FeedbackNexus::FeedbackNexus(Isolate* isolate, Handle<FeedbackVector> vector,
                             FeedbackSlot slot)
    : vector_handle_(vector),
      slot_(slot),
      config_(NexusConfig::FromMainThread(isolate)) {
  kind_ = vector.is_null() ? FeedbackSlotKind::kInvalid : vector->GetKind(slot);
}

FeedbackNexus::FeedbackNexus(Isolate* isolate, Tagged<FeedbackVector> vector,
                             FeedbackSlot slot)
    : vector_(vector),
      slot_(slot),
      config_(NexusConfig::FromMainThread(isolate)) {
  kind_ = vector.is_null() ? FeedbackSlotKind::kInvalid : vector->GetKind(slot);
}

FeedbackNexus::FeedbackNexus(Handle<FeedbackVector> vector, FeedbackSlot slot,
                             const NexusConfig& config)
    : vector_handle_(vector),
      slot_(slot),
      kind_(vector->GetKind(slot, kAcquireLoad)),
      config_(config) {}

DirectHandle<WeakFixedArray> FeedbackNexus::CreateArrayOfSize(int length) {
  DCHECK(config()->can_write());
  DirectHandle<WeakFixedArray> array =
      config()->isolate()->factory()->NewWeakFixedArray(length);
  return array;
}

void FeedbackNexus::ConfigureUninitialized() {
  Isolate* isolate = config()->isolate();
  switch (kind()) {
    case FeedbackSlotKind::kStoreGlobalSloppy:
    case FeedbackSlotKind::kStoreGlobalStrict:
    case FeedbackSlotKind::kLoadGlobalNotInsideTypeof:
    case FeedbackSlotKind::kLoadGlobalInsideTypeof:
      SetFeedback(ClearedValue(isolate), SKIP_WRITE_BARRIER,
                  UninitializedSentinel(), SKIP_WRITE_BARRIER);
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
      SetFeedback(ClearedValue(isolate), SKIP_WRITE_BARRIER);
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
    case FeedbackSlotKind::kTypeOf:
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

    case FeedbackSlotKind::kStringAddAndInternalize:
      if (V8_LIKELY(behavior == ClearBehavior::kDefault)) {
        // We don't clear these, either.
      } else if (!IsCleared()) {
        DCHECK_EQ(behavior, ClearBehavior::kClearAll);
        SetFeedback(Smi::zero(), SKIP_WRITE_BARRIER, UninitializedSentinel(),
                    SKIP_WRITE_BARRIER);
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
  Isolate* isolate = config()->isolate();
  Tagged<MaybeObject> sentinel = MegamorphicSentinel();
  if (GetFeedback() != sentinel) {
    SetFeedback(sentinel, SKIP_WRITE_BARRIER, ClearedValue(isolate));
    return true;
  }

  return false;
}

void FeedbackNexus::ConfigureMegaDOM(const MaybeObjectDirectHandle& handler) {
  DisallowGarbageCollection no_gc;
  Tagged<MaybeObject> sentinel = MegaDOMSentinel();

  SetFeedback(sentinel, SKIP_WRITE_BARRIER, *handler, UPDATE_WRITE_BARRIER);
}

bool FeedbackNexus::ConfigureMegamorphic(IcCheckType property_type) {
  DisallowGarbageCollection no_gc;
  Tagged<MaybeObject> sentinel = MegamorphicSentinel();
  Tagged<MaybeObject> maybe_extra =
      Smi::FromInt(static_cast<int>(property_type));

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
  Tagged<MaybeObject> feedback, extra;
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

      DCHECK(feedback.IsWeakOrCleared());
      if (!feedback.IsCleared() || extra != UninitializedSentinel()) {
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
      if (feedback.IsWeakOrCleared()) {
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
              Cast<WeakFixedArray>(extra_object);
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
      } else if (feedback.IsWeakOrCleared()) {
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
    case FeedbackSlotKind::kBinaryOp:
    case FeedbackSlotKind::kStringAddAndInternalize: {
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
    case FeedbackSlotKind::kTypeOf: {
      if (feedback == Smi::zero()) {
        return InlineCacheState::UNINITIALIZED;
      } else if (feedback == Smi::FromInt(TypeOfFeedback::kAny)) {
        return InlineCacheState::MEGAMORPHIC;
      } else if (base::bits::CountPopulation(
                     static_cast<uint32_t>(feedback.ToSmi().value())) == 1) {
        return InlineCacheState::MONOMORPHIC;
      } else {
        return InlineCacheState::POLYMORPHIC;
      }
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
      } else if (feedback.IsWeakOrCleared()) {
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
      if (feedback.IsWeakOrCleared()) {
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

void FeedbackNexus::ConfigurePropertyCellMode(DirectHandle<PropertyCell> cell) {
  DCHECK(IsGlobalICKind(kind()));
  SetFeedback(MakeWeak(*cell), UPDATE_WRITE_BARRIER, UninitializedSentinel(),
              SKIP_WRITE_BARRIER);
}

#if DEBUG
namespace {
bool shouldStressLexicalIC(int script_context_index, int context_slot_index) {
  return (script_context_index + context_slot_index) % 100 == 0;
}
}  // namespace
#endif

bool FeedbackNexus::ConfigureLexicalVarMode(int script_context_index,
                                            int context_slot_index,
                                            bool immutable) {
  DCHECK(IsGlobalICKind(kind()));
  DCHECK_LE(0, script_context_index);
  DCHECK_LE(0, context_slot_index);
#if DEBUG
  if (v8_flags.stress_ic &&
      shouldStressLexicalIC(script_context_index, context_slot_index)) {
    return false;
  }
#endif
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

void FeedbackNexus::ConfigureHandlerMode(
    const MaybeObjectDirectHandle& handler) {
  DCHECK(IsGlobalICKind(kind()));
  DCHECK(IC::IsHandler(*handler));
  SetFeedback(ClearedValue(config()->isolate()), UPDATE_WRITE_BARRIER, *handler,
              UPDATE_WRITE_BARRIER);
}

void FeedbackNexus::ConfigureCloneObject(
    DirectHandle<Map> source_map, const MaybeObjectHandle& handler_handle) {
  // TODO(olivf): Introduce a CloneHandler to deal with all the logic of this
  // state machine which is now spread between Runtime_CloneObjectIC_Miss and
  // this method.
  auto GetHandler = [=]() {
    if (IsSmi(*handler_handle)) {
      return *handler_handle;
    }
    return MakeWeak(*handler_handle);
  };
  DCHECK(config()->can_write());
  Isolate* isolate = config()->isolate();
  DirectHandle<HeapObject> feedback;
  {
    Tagged<MaybeObject> maybe_feedback = GetFeedback();
    if (maybe_feedback.IsStrongOrWeak()) {
      feedback = direct_handle(maybe_feedback.GetHeapObject(), isolate);
    } else {
      DCHECK(maybe_feedback.IsCleared());
    }
  }
  switch (ic_state()) {
    case InlineCacheState::UNINITIALIZED:
      // Cache the first map seen which meets the fast case requirements.
      SetFeedback(MakeWeak(*source_map), UPDATE_WRITE_BARRIER, GetHandler());
      break;
    case InlineCacheState::MONOMORPHIC:
      if (feedback.is_null() || feedback.is_identical_to(source_map) ||
          Cast<Map>(*feedback)->is_deprecated()) {
        SetFeedback(MakeWeak(*source_map), UPDATE_WRITE_BARRIER, GetHandler());
      } else {
        // Transition to POLYMORPHIC.
        DirectHandle<WeakFixedArray> array =
            CreateArrayOfSize(2 * kCloneObjectPolymorphicEntrySize);
        DisallowGarbageCollection no_gc;
        Tagged<WeakFixedArray> raw_array = *array;
        raw_array->set(0, MakeWeak(*feedback));
        raw_array->set(1, GetFeedbackExtra());
        raw_array->set(2, MakeWeak(*source_map));
        raw_array->set(3, GetHandler());
        SetFeedback(raw_array, UPDATE_WRITE_BARRIER, ClearedValue(isolate));
      }
      break;
    case InlineCacheState::POLYMORPHIC: {
      const int kMaxElements = v8_flags.max_valid_polymorphic_map_count *
                               kCloneObjectPolymorphicEntrySize;
      DirectHandle<WeakFixedArray> array = Cast<WeakFixedArray>(feedback);
      int i = 0;
      for (; i < array->length(); i += kCloneObjectPolymorphicEntrySize) {
        Tagged<MaybeObject> feedback_map = array->get(i);
        if (feedback_map.IsCleared()) break;
        DirectHandle<Map> cached_map(Cast<Map>(feedback_map.GetHeapObject()),
                                     isolate);
        if (cached_map.is_identical_to(source_map) ||
            cached_map->is_deprecated())
          break;
      }

      if (i >= array->length()) {
        if (i == kMaxElements) {
          // Transition to MEGAMORPHIC.
          Tagged<MaybeObject> sentinel = MegamorphicSentinel();
          SetFeedback(sentinel, SKIP_WRITE_BARRIER, ClearedValue(isolate));
          break;
        }

        // Grow polymorphic feedback array.
        DirectHandle<WeakFixedArray> new_array = CreateArrayOfSize(
            array->length() + kCloneObjectPolymorphicEntrySize);
        for (int j = 0; j < array->length(); ++j) {
          new_array->set(j, array->get(j));
        }
        SetFeedback(*new_array);
        array = new_array;
      }

      array->set(i, MakeWeak(*source_map));
      array->set(i + 1, GetHandler());
      break;
    }

    default:
      UNREACHABLE();
  }
}

int FeedbackNexus::GetCallCount() {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = Cast<Object>(GetFeedbackExtra());
  CHECK(IsSmi(call_count));
  uint32_t value = static_cast<uint32_t>(Smi::ToInt(call_count));
  return CallCountField::decode(value);
}

void FeedbackNexus::SetSpeculationMode(SpeculationMode mode) {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = Cast<Object>(GetFeedbackExtra());
  CHECK(IsSmi(call_count));
  uint32_t count = static_cast<uint32_t>(Smi::ToInt(call_count));
  count = SpeculationModeField::update(count, mode);
  Tagged<MaybeObject> feedback = GetFeedback();
  // We could've skipped WB here (since we set the slot to the same value again)
  // but we don't to make WB verification happy.
  SetFeedback(feedback, UPDATE_WRITE_BARRIER, Smi::FromInt(count),
              SKIP_WRITE_BARRIER);
}

SpeculationMode FeedbackNexus::GetSpeculationMode() {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = Cast<Object>(GetFeedbackExtra());
  CHECK(IsSmi(call_count));
  uint32_t value = static_cast<uint32_t>(Smi::ToInt(call_count));
  return SpeculationModeField::decode(value);
}

CallFeedbackContent FeedbackNexus::GetCallFeedbackContent() {
  DCHECK(IsCallICKind(kind()));

  Tagged<Object> call_count = Cast<Object>(GetFeedbackExtra());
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

void FeedbackNexus::ConfigureMonomorphic(
    DirectHandle<Name> name, DirectHandle<Map> receiver_map,
    const MaybeObjectDirectHandle& handler) {
  DCHECK(handler.is_null() || IC::IsHandler(*handler));
  Tagged<NativeContext> native_context =
      config()->isolate()->raw_native_context();
  if (*receiver_map == native_context->js_array_holey_elements_map() ||
      *receiver_map == native_context->js_array_holey_double_elements_map()) {
    Tagged<MaybeObject> maybe_object = GetFeedback();
    Tagged<HeapObject> heap_object;
    if (maybe_object.GetHeapObjectIfWeak(&heap_object) &&
        heap_object == native_context->js_array_holey_smi_elements_map()) {
      if (vector()->smi_elements_to_non_smi_elements_state() ==
          SmiElementsToNonSmiElementsState::kPending) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kTrue);
      } else if (vector()->smi_elements_to_non_smi_elements_state() ==
                 SmiElementsToNonSmiElementsState::kFalse) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kComposited);
      }
    } else {
      if (vector()->smi_elements_to_non_smi_elements_state() ==
          SmiElementsToNonSmiElementsState::kPending) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kFalse);
      } else if (vector()->smi_elements_to_non_smi_elements_state() ==
                 SmiElementsToNonSmiElementsState::kTrue) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kComposited);
      }
    }
  } else if (*receiver_map == native_context->js_array_packed_elements_map() ||
             *receiver_map ==
                 native_context->js_array_packed_double_elements_map()) {
    Tagged<MaybeObject> maybe_object = GetFeedback();
    Tagged<HeapObject> heap_object;
    if (maybe_object.GetHeapObjectIfWeak(&heap_object) &&
        heap_object == native_context->js_array_packed_smi_elements_map()) {
      if (vector()->smi_elements_to_non_smi_elements_state() ==
          SmiElementsToNonSmiElementsState::kPending) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kTrue);
      } else if (vector()->smi_elements_to_non_smi_elements_state() ==
                 SmiElementsToNonSmiElementsState::kFalse) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kComposited);
      }
    } else {
      if (vector()->smi_elements_to_non_smi_elements_state() ==
          SmiElementsToNonSmiElementsState::kPending) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kFalse);
      } else if (vector()->smi_elements_to_non_smi_elements_state() ==
                 SmiElementsToNonSmiElementsState::kTrue) {
        vector()->set_smi_elements_to_non_smi_elements_state(
            SmiElementsToNonSmiElementsState::kComposited);
      }
    }
  }
  if (kind() == FeedbackSlotKind::kDefineKeyedOwnPropertyInLiteral) {
    SetFeedback(MakeWeak(*receiver_map), UPDATE_WRITE_BARRIER, *name);
  } else {
    if (name.is_null()) {
      SetFeedback(MakeWeak(*receiver_map), UPDATE_WRITE_BARRIER, *handler);
    } else {
      DirectHandle<WeakFixedArray> array = CreateArrayOfSize(2);
      array->set(0, MakeWeak(*receiver_map));
      array->set(1, *handler);
      SetFeedback(*name, UPDATE_WRITE_BARRIER, *array);
    }
  }
}

void FeedbackNexus::ConfigurePolymorphic(
    DirectHandle<Name> name, MapsAndHandlers const& maps_and_handlers) {
  int receiver_count = static_cast<int>(maps_and_handlers.size());
  DCHECK_GT(receiver_count, 1);
  DirectHandle<WeakFixedArray> array = CreateArrayOfSize(receiver_count * 2);

  for (int current = 0; current < receiver_count; ++current) {
    auto [map, handler] = maps_and_handlers[current];
    array->set(current * 2, MakeWeak(*map));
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

MaybeObjectHandle FeedbackNexus::ExtractMegaDOMHandler() {
  DCHECK(ic_state() == InlineCacheState::MEGADOM);
  DisallowGarbageCollection no_gc;

  auto pair = GetFeedbackPair();
  Tagged<MaybeObject> maybe_handler = pair.second;
  if (!maybe_handler.IsCleared()) {
    MaybeObjectHandle handler = config()->NewHandle(maybe_handler);
    return handler;
  }

  return MaybeObjectHandle();
}

int FeedbackNexus::ExtractMapsAndHandlers(MapsAndHandlers* maps_and_handlers,
                                          TryUpdateHandler map_handler) const {
  DCHECK(!IsDefineKeyedOwnPropertyInLiteralKind(kind()));
  DisallowGarbageCollection no_gc;
  int found = 0;

  for (FeedbackIterator it(this); !it.done(); it.Advance()) {
    Handle<Map> map = config()->NewHandle(it.map());
    Tagged<MaybeObject> maybe_handler = it.handler();
    if (!maybe_handler.IsCleared()) {
      DCHECK(IC::IsHandler(maybe_handler));
      MaybeObjectHandle handler = config()->NewHandle(maybe_handler);
      if (map_handler && !(map_handler(map).ToHandle(&map))) {
        continue;
      }
      maps_and_handlers->emplace_back(map, handler);
      found++;
    }
  }

  return found;
}

MaybeObjectDirectHandle FeedbackNexus::FindHandlerForMap(
    DirectHandle<Map> map) const {
  DCHECK(!IsStoreInArrayLiteralICKind(kind()));

  for (FeedbackIterator it(this); !it.done(); it.Advance()) {
    if (it.map() == *map && !it.handler().IsCleared()) {
      return config()->NewHandle(it.handler());
    }
  }
  return MaybeObjectDirectHandle();
}

Tagged<Name> FeedbackNexus::GetName() const {
  if (IsKeyedStoreICKind(kind()) || IsKeyedLoadICKind(kind()) ||
      IsKeyedHasICKind(kind()) || IsDefineKeyedOwnICKind(kind())) {
    Tagged<MaybeObject> feedback = GetFeedback();
    if (IsPropertyNameFeedback(feedback)) {
      return Cast<Name>(feedback.GetHeapObjectAssumeStrong());
    }
  }
  if (IsDefineKeyedOwnPropertyInLiteralKind(kind())) {
    Tagged<MaybeObject> extra = GetFeedbackExtra();
    if (IsPropertyNameFeedback(extra)) {
      return Cast<Name>(extra.GetHeapObjectAssumeStrong());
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
  MapsAndHandlers maps_and_handlers(isolate_);
  ExtractMapsAndHandlers(&maps_and_handlers);
  KeyedAccessLoadMode mode = KeyedAccessLoadMode::kInBounds;
  for (auto [_, handler] : maps_and_handlers) {
    mode = GeneralizeKeyedAccessLoadMode(
        mode, LoadHandler::GetKeyedAccessLoadMode(*handler));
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

  MapsAndHandlers maps_and_handlers(isolate_);
  ExtractMapsAndHandlers(&maps_and_handlers);
  for (auto [_, maybe_code_handler] : maps_and_handlers) {
    // The first handler that isn't the slow handler will have the bits we need.
    Builtin builtin_handler = Builtin::kNoBuiltinId;
    if (IsStoreHandler(*maybe_code_handler.object())) {
      auto data_handler = Cast<StoreHandler>(maybe_code_handler.object());

      if (IsSmi(data_handler->smi_handler())) {
        // Decode the KeyedAccessStoreMode information from the Handler.
        mode =
            StoreHandler::GetKeyedAccessStoreMode(data_handler->smi_handler());
        if (!StoreModeIsInBounds(mode)) return mode;
        continue;
      } else {
        Tagged<Code> code = Cast<Code>(data_handler->smi_handler());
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
      Tagged<Code> code = Cast<Code>(*maybe_code_handler.object());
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
  Tagged<MaybeObject> feedback = pair.first;
  if (feedback == MegamorphicSentinel()) {
    return static_cast<IcCheckType>(Smi::ToInt(Cast<Smi>(pair.second)));
  }
  Tagged<MaybeObject> maybe_name =
      IsDefineKeyedOwnPropertyInLiteralKind(kind()) ||
              IsDefineKeyedOwnICKind(kind())
          ? pair.second
          : feedback;
  return IsPropertyNameFeedback(maybe_name) ? IcCheckType::kProperty
                                            : IcCheckType::kElement;
}

BinaryOperationHint FeedbackNexus::GetBinaryOperationFeedback() const {
  DCHECK(kind() == FeedbackSlotKind::kBinaryOp ||
         kind() == FeedbackSlotKind::kStringAddAndInternalize);
  int feedback = GetFeedback().ToSmi().value();
  return BinaryOperationHintFromFeedback(feedback);
}

CompareOperationHint FeedbackNexus::GetCompareOperationFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kCompareOp);
  int feedback = GetFeedback().ToSmi().value();
  return CompareOperationHintFromFeedback(feedback);
}

TypeOfFeedback::Result FeedbackNexus::GetTypeOfFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kTypeOf);
  return static_cast<TypeOfFeedback::Result>(GetFeedback().ToSmi().value());
}

ForInHint FeedbackNexus::GetForInFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kForIn);
  int feedback = GetFeedback().ToSmi().value();
  return ForInHintFromFeedback(static_cast<ForInFeedback>(feedback));
}

MaybeDirectHandle<JSObject> FeedbackNexus::GetConstructorFeedback() const {
  DCHECK_EQ(kind(), FeedbackSlotKind::kInstanceOf);
  Tagged<MaybeObject> feedback = GetFeedback();
  Tagged<HeapObject> heap_object;
  if (feedback.GetHeapObjectIfWeak(&heap_object)) {
    return config()->NewHandle(Cast<JSObject>(heap_object));
  }
  return MaybeDirectHandle<JSObject>();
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
  Tagged<MaybeObject> feedback = pair.first;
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
          Cast<WeakFixedArray>(pair.second.GetHeapObjectAssumeStrong()));
    } else {
      polymorphic_feedback_ =
          nexus->config()->NewHandle(Cast<WeakFixedArray>(heap_object));
    }
    AdvancePolymorphic();
  } else if (feedback.GetHeapObjectIfWeak(&heap_object)) {
    state_ = kMonomorphic;
    Tagged<MaybeObject> handler = pair.second;
    map_ = Cast<Map>(heap_object);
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
      Tagged<MaybeObject> handler =
          polymorphic_feedback_->get(index_ + kHandlerOffset);
      map_ = Cast<Map>(heap_object);
      handler_ = handler;
      index_ += kEntrySize;
      return;
    }
    index_ += kEntrySize;
  }

  CHECK_EQ(index_, length);
  done_ = true;
}
}  // namespace v8::internal
