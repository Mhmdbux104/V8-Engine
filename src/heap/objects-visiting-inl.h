// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_OBJECTS_VISITING_INL_H_
#define V8_HEAP_OBJECTS_VISITING_INL_H_

#include <optional>

#include "src/base/logging.h"
#include "src/heap/mark-compact.h"
#include "src/heap/object-lock-inl.h"
#include "src/heap/objects-visiting.h"
#include "src/objects/arguments.h"
#include "src/objects/bytecode-array.h"
#include "src/objects/call-site-info.h"
#include "src/objects/data-handler-inl.h"
#include "src/objects/feedback-vector.h"
#include "src/objects/free-space-inl.h"
#include "src/objects/heap-object.h"
#include "src/objects/js-array-buffer-inl.h"
#include "src/objects/js-array-buffer.h"
#include "src/objects/js-atomics-synchronization.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-weak-refs-inl.h"
#include "src/objects/literal-objects-inl.h"
#include "src/objects/map.h"
#include "src/objects/module-inl.h"
#include "src/objects/objects-body-descriptors-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/oddball.h"
#include "src/objects/ordered-hash-table.h"
#include "src/objects/property-cell.h"
#include "src/objects/prototype-info.h"
#include "src/objects/shared-function-info.h"
#include "src/objects/source-text-module.h"
#include "src/objects/string.h"
#include "src/objects/swiss-name-dictionary.h"
#include "src/objects/synthetic-module-inl.h"
#include "src/objects/synthetic-module.h"
#include "src/objects/templates.h"
#include "src/objects/torque-defined-classes.h"
#include "src/objects/visitors.h"

#if V8_ENABLE_WEBASSEMBLY
#include "src/wasm/wasm-objects.h"
#endif  // V8_ENABLE_WEBASSEMBLY

namespace v8 {
namespace internal {

template <VisitorId visitor_id>
inline bool ContainsReadOnlyMap(PtrComprCageBase, Tagged<HeapObject>) {
  return false;
}

// List of visitor ids that can only appear in read-only maps. Unfortunately,
// these are generally contained in all other lists. Adding an instance type
// here optimizes handling in visitors that do not need to Map objects with such
// visitor ids.
#define READ_ONLY_MAPS_VISITOR_ID_LIST(V) \
  V(AccessorInfo)                         \
  V(AllocationSite)                       \
  V(BigInt)                               \
  V(BytecodeArray)                        \
  V(BytecodeWrapper)                      \
  V(ByteArray)                            \
  V(Cell)                                 \
  V(Code)                                 \
  V(CodeWrapper)                          \
  V(DataHandler)                          \
  V(DataObject)                           \
  V(DescriptorArray)                      \
  V(EmbedderDataArray)                    \
  V(ExternalString)                       \
  V(FeedbackCell)                         \
  V(FeedbackMetadata)                     \
  V(FeedbackVector)                       \
  V(FixedArray)                           \
  V(FixedDoubleArray)                     \
  V(FunctionTemplateInfo)                 \
  V(InstructionStream)                    \
  V(PreparseData)                         \
  V(PropertyArray)                        \
  V(PropertyCell)                         \
  V(PrototypeInfo)                        \
  V(ScopeInfo)                            \
  V(SeqOneByteString)                     \
  V(SeqTwoByteString)                     \
  V(SharedFunctionInfo)                   \
  V(ShortcutCandidate)                    \
  V(SlicedString)                         \
  V(SloppyArgumentsElements)              \
  V(Symbol)                               \
  V(ThinString)                           \
  V(TransitionArray)                      \
  V(UncompiledDataWithoutPreparseData)    \
  V(UncompiledDataWithPreparseData)       \
  V(WeakArrayList)                        \
  V(WeakFixedArray)

#define DEFINE_READ_ONLY_MAP_SPECIALIZATION(VisitorIdType)                    \
  template <>                                                                 \
  inline bool ContainsReadOnlyMap<VisitorId::kVisit##VisitorIdType>(          \
      PtrComprCageBase cage_base, Tagged<HeapObject> object) {                \
    /* If you see this DCHECK fail we encountered a Map with a VisitorId that \
     * should have only ever appeared in read-only space. */                  \
    DCHECK(InReadOnlySpace(object->map(cage_base)));                          \
    return true;                                                              \
  }
READ_ONLY_MAPS_VISITOR_ID_LIST(DEFINE_READ_ONLY_MAP_SPECIALIZATION)
#undef DEFINE_READ_ONLY_MAP_SPECIALIZATION
#undef READ_ONLY_MAPS_VISITOR_ID_LIST

template <typename ResultType, typename ConcreteVisitor>
HeapVisitor<ResultType, ConcreteVisitor>::HeapVisitor(
    PtrComprCageBase cage_base, PtrComprCageBase code_cage_base)
    : ObjectVisitorWithCageBases(cage_base, code_cage_base) {}

template <typename ResultType, typename ConcreteVisitor>
HeapVisitor<ResultType, ConcreteVisitor>::HeapVisitor(Isolate* isolate)
    : ObjectVisitorWithCageBases(isolate) {}

template <typename ResultType, typename ConcreteVisitor>
HeapVisitor<ResultType, ConcreteVisitor>::HeapVisitor(Heap* heap)
    : ObjectVisitorWithCageBases(heap) {}

template <typename ResultType, typename ConcreteVisitor>
template <typename T>
Tagged<T> HeapVisitor<ResultType, ConcreteVisitor>::Cast(
    Tagged<HeapObject> object) {
  return T::cast(object);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::Visit(
    Tagged<HeapObject> object) {
  return Visit(object->map(cage_base()), object);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::Visit(
    Tagged<Map> map, Tagged<HeapObject> object) {
  ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);

  const int instance_type = map->instance_type();

  if (instance_type < FIRST_NONSTRING_TYPE) {
    switch (instance_type & kStringRepresentationMask) {
      case kSeqStringTag:
        if ((instance_type & kStringEncodingMask) == kOneByteStringTag) {
          return visitor->VisitSeqOneByteString(
              map, ConcreteVisitor::template Cast<SeqOneByteString>(object));
        } else {
          return visitor->VisitSeqTwoByteString(
              map, ConcreteVisitor::template Cast<SeqTwoByteString>(object));
        }
      case kConsStringTag:
        if (IsShortcutCandidate(instance_type)) {
          return visitor->VisitShortcutCandidate(
              map, ConcreteVisitor::template Cast<ConsString>(object));
        } else {
          return visitor->VisitConsString(
              map, ConcreteVisitor::template Cast<ConsString>(object));
        }

      case kSlicedStringTag:
        return visitor->VisitSlicedString(
            map, ConcreteVisitor::template Cast<SlicedString>(object));

      case kExternalStringTag:
        return visitor->VisitExternalString(
            map, ConcreteVisitor::template Cast<ExternalString>(object));

      case kThinStringTag:
        return visitor->VisitThinString(
            map, ConcreteVisitor::template Cast<ThinString>(object));
    }
    UNREACHABLE();
  }

  if (InstanceTypeChecker::IsJSApiObject(map->instance_type())) {
    return visitor->VisitJSApiObject(
        map, ConcreteVisitor::template Cast<JSObject>(object));
  }

  switch (instance_type) {
    case EXTERNAL_POINTER_ARRAY_TYPE:
      return visitor->VisitExternalPointerArray(
          map, ConcreteVisitor::template Cast<ExternalPointerArray>(object));
    case FREE_SPACE_TYPE:
      return visitor->VisitFreeSpace(
          map, ConcreteVisitor::template Cast<FreeSpace>(object));
    case EMBEDDER_DATA_ARRAY_TYPE:
      return visitor->VisitEmbedderDataArray(
          map, ConcreteVisitor::template Cast<EmbedderDataArray>(object));

    case NAME_TO_INDEX_HASH_TABLE_TYPE:
    case REGISTERED_SYMBOL_TABLE_TYPE:
    case HASH_TABLE_TYPE:
    case ORDERED_HASH_MAP_TYPE:
    case ORDERED_HASH_SET_TYPE:
    case ORDERED_NAME_DICTIONARY_TYPE:
    case NAME_DICTIONARY_TYPE:
    case GLOBAL_DICTIONARY_TYPE:
    case NUMBER_DICTIONARY_TYPE:
    case SIMPLE_NUMBER_DICTIONARY_TYPE:
      return visitor->VisitFixedArray(
          map, ConcreteVisitor::template Cast<FixedArray>(object));

    case SLOPPY_ARGUMENTS_ELEMENTS_TYPE:
      return visitor->VisitSloppyArgumentsElements(
          map, ConcreteVisitor::template Cast<SloppyArgumentsElements>(object));

    case AWAIT_CONTEXT_TYPE:
    case BLOCK_CONTEXT_TYPE:
    case CATCH_CONTEXT_TYPE:
    case DEBUG_EVALUATE_CONTEXT_TYPE:
    case EVAL_CONTEXT_TYPE:
    case FUNCTION_CONTEXT_TYPE:
    case MODULE_CONTEXT_TYPE:
    case SCRIPT_CONTEXT_TYPE:
    case WITH_CONTEXT_TYPE:
      return visitor->VisitContext(
          map, ConcreteVisitor::template Cast<Context>(object));

    case NATIVE_CONTEXT_TYPE:
      return visitor->VisitNativeContext(
          map, ConcreteVisitor::template Cast<NativeContext>(object));

    case EPHEMERON_HASH_TABLE_TYPE:
      return visitor->VisitEphemeronHashTable(
          map, ConcreteVisitor::template Cast<EphemeronHashTable>(object));

    case PROPERTY_ARRAY_TYPE:
      return visitor->VisitPropertyArray(
          map, ConcreteVisitor::template Cast<PropertyArray>(object));

    case FEEDBACK_CELL_TYPE:
      return visitor->VisitFeedbackCell(
          map, ConcreteVisitor::template Cast<FeedbackCell>(object));

    case FEEDBACK_METADATA_TYPE:
      return visitor->VisitFeedbackMetadata(
          map, ConcreteVisitor::template Cast<FeedbackMetadata>(object));

    case ODDBALL_TYPE:
      return visitor->VisitOddball(
          map, ConcreteVisitor::template Cast<Oddball>(object));

    case HOLE_TYPE:
      return visitor->VisitHole(map,
                                ConcreteVisitor::template Cast<Hole>(object));

    case MAP_TYPE:
      return visitor->VisitMap(map,
                               ConcreteVisitor::template Cast<Map>(object));

    case CELL_TYPE:
      return visitor->VisitCell(map,
                                ConcreteVisitor::template Cast<Cell>(object));

    case PROPERTY_CELL_TYPE:
      return visitor->VisitPropertyCell(
          map, ConcreteVisitor::template Cast<PropertyCell>(object));

    case CONST_TRACKING_LET_CELL_TYPE:
      return visitor->VisitConstTrackingLetCell(
          map, ConcreteVisitor::template Cast<ConstTrackingLetCell>(object));

    case TRANSITION_ARRAY_TYPE:
      return visitor->VisitTransitionArray(
          map, ConcreteVisitor::template Cast<TransitionArray>(object));

    case JS_WEAK_MAP_TYPE:
    case JS_WEAK_SET_TYPE:
      return visitor->VisitJSWeakCollection(
          map, ConcreteVisitor::template Cast<JSWeakCollection>(object));

    case ACCESSOR_INFO_TYPE:
      return visitor->VisitAccessorInfo(
          map, ConcreteVisitor::template Cast<AccessorInfo>(object));

    case FUNCTION_TEMPLATE_INFO_TYPE:
      return visitor->VisitFunctionTemplateInfo(
          map, ConcreteVisitor::template Cast<FunctionTemplateInfo>(object));

    case OBJECT_TEMPLATE_INFO_TYPE:
      return visitor->VisitStruct(
          map, ConcreteVisitor::template Cast<HeapObject>(object));

    case JS_PROXY_TYPE:
      return visitor->VisitStruct(
          map, ConcreteVisitor::template Cast<HeapObject>(object));

    case SYMBOL_TYPE:
      return visitor->VisitSymbol(
          map, ConcreteVisitor::template Cast<Symbol>(object));

    case JS_ARRAY_BUFFER_TYPE:
      return visitor->VisitJSArrayBuffer(
          map, ConcreteVisitor::template Cast<JSArrayBuffer>(object));

    case JS_DATA_VIEW_TYPE:
    case JS_RAB_GSAB_DATA_VIEW_TYPE:
      return visitor->VisitJSDataViewOrRabGsabDataView(
          map,
          ConcreteVisitor::template Cast<JSDataViewOrRabGsabDataView>(object));

    case JS_EXTERNAL_OBJECT_TYPE:
      return visitor->VisitJSExternalObject(
          map, ConcreteVisitor::template Cast<JSExternalObject>(object));

    case JS_FUNCTION_TYPE:
    case JS_CLASS_CONSTRUCTOR_TYPE:
    case JS_PROMISE_CONSTRUCTOR_TYPE:
    case JS_REG_EXP_CONSTRUCTOR_TYPE:
    case JS_ARRAY_CONSTRUCTOR_TYPE:
#define TYPED_ARRAY_CONSTRUCTORS_SWITCH(Type, type, TYPE, Ctype) \
  case TYPE##_TYPED_ARRAY_CONSTRUCTOR_TYPE:
      TYPED_ARRAYS(TYPED_ARRAY_CONSTRUCTORS_SWITCH)
#undef TYPED_ARRAY_CONSTRUCTORS_SWITCH
      return visitor->VisitJSFunction(
          map, ConcreteVisitor::template Cast<JSFunction>(object));

    case JS_TYPED_ARRAY_TYPE:
      return visitor->VisitJSTypedArray(
          map, ConcreteVisitor::template Cast<JSTypedArray>(object));

    case SMALL_ORDERED_HASH_MAP_TYPE:
      return visitor->VisitSmallOrderedHashMap(
          map, ConcreteVisitor::template Cast<SmallOrderedHashMap>(object));

    case SMALL_ORDERED_HASH_SET_TYPE:
      return visitor->VisitSmallOrderedHashSet(
          map, ConcreteVisitor::template Cast<SmallOrderedHashSet>(object));

    case SMALL_ORDERED_NAME_DICTIONARY_TYPE:
      return visitor->VisitSmallOrderedNameDictionary(
          map,
          ConcreteVisitor::template Cast<SmallOrderedNameDictionary>(object));

    case SWISS_NAME_DICTIONARY_TYPE:
      return visitor->VisitSwissNameDictionary(
          map, ConcreteVisitor::template Cast<SwissNameDictionary>(object));

    case SHARED_FUNCTION_INFO_TYPE:
      return visitor->VisitSharedFunctionInfo(
          map, ConcreteVisitor::template Cast<SharedFunctionInfo>(object));

    case PREPARSE_DATA_TYPE:
      return visitor->VisitPreparseData(
          map, ConcreteVisitor::template Cast<PreparseData>(object));

    case COVERAGE_INFO_TYPE:
      return visitor->VisitCoverageInfo(
          map, ConcreteVisitor::template Cast<CoverageInfo>(object));

    case JS_ARGUMENTS_OBJECT_TYPE:
    case JS_ARRAY_ITERATOR_PROTOTYPE_TYPE:
    case JS_ARRAY_ITERATOR_TYPE:
    case JS_ARRAY_TYPE:
    case JS_ASYNC_FROM_SYNC_ITERATOR_TYPE:
    case JS_ASYNC_FUNCTION_OBJECT_TYPE:
    case JS_ASYNC_GENERATOR_OBJECT_TYPE:
    case JS_CONTEXT_EXTENSION_OBJECT_TYPE:
    case JS_DISPOSABLE_STACK_TYPE:
    case JS_DATE_TYPE:
    case JS_ERROR_TYPE:
    case JS_GENERATOR_OBJECT_TYPE:
    case JS_ITERATOR_FILTER_HELPER_TYPE:
    case JS_ITERATOR_MAP_HELPER_TYPE:
    case JS_ITERATOR_TAKE_HELPER_TYPE:
    case JS_ITERATOR_DROP_HELPER_TYPE:
    case JS_ITERATOR_FLAT_MAP_HELPER_TYPE:
    case JS_ITERATOR_PROTOTYPE_TYPE:
    case JS_MAP_ITERATOR_PROTOTYPE_TYPE:
    case JS_MAP_KEY_ITERATOR_TYPE:
    case JS_MAP_KEY_VALUE_ITERATOR_TYPE:
    case JS_MAP_TYPE:
    case JS_MAP_VALUE_ITERATOR_TYPE:
    case JS_MESSAGE_OBJECT_TYPE:
    case JS_MODULE_NAMESPACE_TYPE:
    case JS_OBJECT_PROTOTYPE_TYPE:
    case JS_OBJECT_TYPE:
    case JS_PRIMITIVE_WRAPPER_TYPE:
    case JS_PROMISE_PROTOTYPE_TYPE:
    case JS_PROMISE_TYPE:
    case JS_REG_EXP_PROTOTYPE_TYPE:
    case JS_REG_EXP_STRING_ITERATOR_TYPE:
    case JS_REG_EXP_TYPE:
    case JS_SET_ITERATOR_PROTOTYPE_TYPE:
    case JS_SET_KEY_VALUE_ITERATOR_TYPE:
    case JS_SET_PROTOTYPE_TYPE:
    case JS_SET_TYPE:
    case JS_SET_VALUE_ITERATOR_TYPE:
    case JS_SHADOW_REALM_TYPE:
    case JS_SHARED_ARRAY_TYPE:
    case JS_SHARED_STRUCT_TYPE:
    case JS_STRING_ITERATOR_PROTOTYPE_TYPE:
    case JS_STRING_ITERATOR_TYPE:
    case JS_TEMPORAL_CALENDAR_TYPE:
    case JS_TEMPORAL_DURATION_TYPE:
    case JS_TEMPORAL_INSTANT_TYPE:
    case JS_TEMPORAL_PLAIN_DATE_TYPE:
    case JS_TEMPORAL_PLAIN_DATE_TIME_TYPE:
    case JS_TEMPORAL_PLAIN_MONTH_DAY_TYPE:
    case JS_TEMPORAL_PLAIN_TIME_TYPE:
    case JS_TEMPORAL_PLAIN_YEAR_MONTH_TYPE:
    case JS_TEMPORAL_TIME_ZONE_TYPE:
    case JS_TEMPORAL_ZONED_DATE_TIME_TYPE:
    case JS_TYPED_ARRAY_PROTOTYPE_TYPE:
    case JS_VALID_ITERATOR_WRAPPER_TYPE:
    case JS_RAW_JSON_TYPE:
#ifdef V8_INTL_SUPPORT
    case JS_V8_BREAK_ITERATOR_TYPE:
    case JS_COLLATOR_TYPE:
    case JS_DATE_TIME_FORMAT_TYPE:
    case JS_DISPLAY_NAMES_TYPE:
    case JS_DURATION_FORMAT_TYPE:
    case JS_LIST_FORMAT_TYPE:
    case JS_LOCALE_TYPE:
    case JS_NUMBER_FORMAT_TYPE:
    case JS_PLURAL_RULES_TYPE:
    case JS_RELATIVE_TIME_FORMAT_TYPE:
    case JS_SEGMENT_ITERATOR_TYPE:
    case JS_SEGMENTER_TYPE:
    case JS_SEGMENTS_TYPE:
#endif  // V8_INTL_SUPPORT
#if V8_ENABLE_WEBASSEMBLY
    case WASM_TAG_OBJECT_TYPE:
    case WASM_EXCEPTION_PACKAGE_TYPE:
    case WASM_GLOBAL_OBJECT_TYPE:
    case WASM_MEMORY_OBJECT_TYPE:
    case WASM_MODULE_OBJECT_TYPE:
    case WASM_TABLE_OBJECT_TYPE:
    case WASM_VALUE_OBJECT_TYPE:
#endif  // V8_ENABLE_WEBASSEMBLY
    case JS_BOUND_FUNCTION_TYPE:
    case JS_WRAPPED_FUNCTION_TYPE: {
      // Is GetEmbedderFieldCount(map) > 0 for Atomics.Mutex?
      const bool has_raw_data_fields =
          COMPRESS_POINTERS_BOOL && JSObject::GetEmbedderFieldCount(map) > 0;
      return has_raw_data_fields
                 ? visitor->VisitJSObject(
                       map, ConcreteVisitor::template Cast<JSObject>(object))
                 : visitor->VisitJSObjectFast(
                       map, ConcreteVisitor::template Cast<JSObject>(object));
    }
    case JS_API_OBJECT_TYPE:
    case JS_GLOBAL_PROXY_TYPE:
    case JS_GLOBAL_OBJECT_TYPE:
    case JS_SPECIAL_API_OBJECT_TYPE:
      return visitor->VisitJSApiObject(
          map, ConcreteVisitor::template Cast<JSObject>(object));

    case JS_WEAK_REF_TYPE:
      return visitor->VisitJSWeakRef(
          map, ConcreteVisitor::template Cast<JSWeakRef>(object));

    case WEAK_CELL_TYPE:
      return visitor->VisitWeakCell(
          map, ConcreteVisitor::template Cast<WeakCell>(object));

    case JS_FINALIZATION_REGISTRY_TYPE:
      return visitor->VisitJSFinalizationRegistry(
          map, ConcreteVisitor::template Cast<JSFinalizationRegistry>(object));

    case JS_ATOMICS_MUTEX_TYPE:
    case JS_ATOMICS_CONDITION_TYPE:
      return visitor->VisitJSSynchronizationPrimitive(
          map,
          ConcreteVisitor::template Cast<JSSynchronizationPrimitive>(object));

    case FILLER_TYPE:
    case HEAP_NUMBER_TYPE:
      return visitor->VisitDataObject(
          map, ConcreteVisitor::template Cast<HeapObject>(object));

    case FOREIGN_TYPE:
      return visitor->VisitForeign(
          map, ConcreteVisitor::template Cast<Foreign>(object));

    case BIGINT_TYPE:
      return visitor->VisitBigInt(
          map, ConcreteVisitor::template Cast<BigInt>(object));

    case ALLOCATION_SITE_TYPE:
      return visitor->VisitAllocationSite(
          map, ConcreteVisitor::template Cast<AllocationSite>(object));

#define MAKE_STRUCT_CASE(TYPE, Name, name) case TYPE:
      STRUCT_LIST(MAKE_STRUCT_CASE)
#undef MAKE_STRUCT_CASE
      if (instance_type == PROTOTYPE_INFO_TYPE) {
        return visitor->VisitPrototypeInfo(
            map, ConcreteVisitor::template Cast<PrototypeInfo>(object));
      }
      if (instance_type == DEBUG_INFO_TYPE) {
        return visitor->VisitDebugInfo(
            map, ConcreteVisitor::template Cast<DebugInfo>(object));
      }
      if (instance_type == CALL_SITE_INFO_TYPE) {
        return visitor->VisitCallSiteInfo(
            map, ConcreteVisitor::template Cast<CallSiteInfo>(object));
      }
      if (instance_type == BYTECODE_WRAPPER_TYPE) {
        return visitor->VisitBytecodeWrapper(
            map, ConcreteVisitor::template Cast<BytecodeWrapper>(object));
      }
      if (instance_type == CODE_WRAPPER_TYPE) {
        return visitor->VisitCodeWrapper(
            map, ConcreteVisitor::template Cast<CodeWrapper>(object));
      }
      if (instance_type == INTERPRETER_DATA_TYPE) {
        return visitor->VisitInterpreterData(
            map, ConcreteVisitor::template Cast<InterpreterData>(object));
      }
      return visitor->VisitStruct(
          map, ConcreteVisitor::template Cast<HeapObject>(object));

    case LOAD_HANDLER_TYPE:
    case STORE_HANDLER_TYPE:
      return visitor->VisitDataHandler(
          map, ConcreteVisitor::template Cast<DataHandler>(object));

    case SOURCE_TEXT_MODULE_TYPE:
      return visitor->VisitSourceTextModule(
          map, ConcreteVisitor::template Cast<SourceTextModule>(object));
    case SYNTHETIC_MODULE_TYPE:
      return visitor->VisitSyntheticModule(
          map, ConcreteVisitor::template Cast<SyntheticModule>(object));

#if V8_ENABLE_WEBASSEMBLY
    case WASM_INSTANCE_OBJECT_TYPE:
      return visitor->VisitWasmInstanceObject(
          map, ConcreteVisitor::template Cast<WasmInstanceObject>(object));
    case WASM_ARRAY_TYPE:
      return visitor->VisitWasmArray(
          map, ConcreteVisitor::template Cast<WasmArray>(object));
    case WASM_STRUCT_TYPE:
      return visitor->VisitWasmStruct(
          map, ConcreteVisitor::template Cast<WasmStruct>(object));
    case WASM_CONTINUATION_OBJECT_TYPE:
      return visitor->VisitWasmContinuationObject(
          map, ConcreteVisitor::template Cast<WasmContinuationObject>(object));
    case WASM_TYPE_INFO_TYPE:
      return visitor->VisitWasmTypeInfo(
          map, ConcreteVisitor::template Cast<WasmTypeInfo>(object));
    case WASM_RESUME_DATA_TYPE:
      return visitor->VisitWasmResumeData(
          map, ConcreteVisitor::template Cast<WasmResumeData>(object));
    case WASM_FUNC_REF_TYPE:
      return visitor->VisitWasmFuncRef(
          map, ConcreteVisitor::template Cast<WasmFuncRef>(object));
    case WASM_SUSPENDER_OBJECT_TYPE:
      return visitor->VisitWasmSuspenderObject(
          map, ConcreteVisitor::template Cast<WasmSuspenderObject>(object));
    case WASM_SUSPENDING_OBJECT_TYPE:
      return visitor->VisitWasmSuspendingObject(
          map, ConcreteVisitor::template Cast<WasmSuspendingObject>(object));
    case WASM_NULL_TYPE:
      return visitor->VisitWasmNull(
          map, ConcreteVisitor::template Cast<WasmNull>(object));
#endif  // V8_ENABLE_WEBASSEMBLY

#define MAKE_TQ_CASE(TYPE, Name)     \
  case TYPE:                         \
    return visitor->Visit##Name(map, \
                                ConcreteVisitor::template Cast<Name>(object));
      TORQUE_INSTANCE_TYPE_TO_BODY_DESCRIPTOR_LIST(MAKE_TQ_CASE)
#undef MAKE_TQ_CASE

#define CASE(TypeCamelCase, TYPE_UPPER_CASE) \
  case TYPE_UPPER_CASE##_TYPE:               \
    return visitor->Visit##TypeCamelCase(    \
        map, ConcreteVisitor::template Cast<TypeCamelCase>(object));
      SIMPLE_HEAP_OBJECT_LIST2(CASE)
      CONCRETE_TRUSTED_OBJECT_TYPE_LIST2(CASE)
#undef CASE

    default:
      break;  // UNREACHABLE() below.
  }

  // TODO(chromium:327992715): Remove once we have some clarity why execution
  // can reach this point.
  {
    Isolate* isolate;
    if (GetIsolateFromHeapObject(object, &isolate)) {
      isolate->PushParamsAndDie(
          reinterpret_cast<void*>(object.ptr()),
          reinterpret_cast<void*>(map.ptr()),
          reinterpret_cast<void*>(static_cast<intptr_t>(map->visitor_id())));
    }
  }
  UNREACHABLE();
  // Make the compiler happy.
  return ResultType();
}

template <typename ResultType, typename ConcreteVisitor>
template <VisitorId visitor_id>
void HeapVisitor<ResultType, ConcreteVisitor>::VisitMapPointerIfNeeded(
    Tagged<HeapObject> host) {
  DCHECK(!host->map_word(cage_base(), kRelaxedLoad).IsForwardingAddress());
  if constexpr (!ConcreteVisitor::ShouldVisitMapPointer()) {
    return;
  }
  if constexpr (!ConcreteVisitor::ShouldVisitReadOnlyMapPointer()) {
    if (ContainsReadOnlyMap<visitor_id>(cage_base(), host)) {
      return;
    }
  }
  static_cast<ConcreteVisitor*>(this)->VisitMapPointer(host);
}

#define VISIT(TypeName)                                                      \
  template <typename ResultType, typename ConcreteVisitor>                   \
  ResultType HeapVisitor<ResultType, ConcreteVisitor>::Visit##TypeName(      \
      Tagged<Map> map, Tagged<TypeName> object) {                            \
    ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);          \
    /* If you see the following DCHECK fail, then the size computation of    \
     * BodyDescriptor doesn't match the size return via obj.Size(). This is  \
     * problematic as the GC requires those sizes to match for accounting    \
     * reasons. The fix likely involves adding a padding field in the object \
     * defintions. */                                                        \
    DCHECK_EQ(object->SizeFromMap(map),                                      \
              ObjectTraits<TypeName>::BodyDescriptor::SizeOf(map, object));  \
    visitor->template VisitMapPointerIfNeeded<VisitorId::kVisit##TypeName>(  \
        object);                                                             \
    const int size =                                                         \
        ObjectTraits<TypeName>::BodyDescriptor::SizeOf(map, object);         \
    ObjectTraits<TypeName>::BodyDescriptor::IterateBody(map, object, size,   \
                                                        visitor);            \
    return static_cast<ResultType>(size);                                    \
  }

TYPED_VISITOR_ID_LIST(VISIT)
TORQUE_VISITOR_ID_LIST(VISIT)
TRUSTED_VISITOR_ID_LIST(VISIT)
#undef VISIT

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitShortcutCandidate(
    Tagged<Map> map, Tagged<ConsString> object) {
  return static_cast<ConcreteVisitor*>(this)->VisitConsString(map, object);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitDataObject(
    Tagged<Map> map, Tagged<HeapObject> object) {
  ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);
  int size = map->instance_size();
  visitor->template VisitMapPointerIfNeeded<VisitorId::kVisitDataObject>(
      object);
  return static_cast<ResultType>(size);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitJSObjectFast(
    Tagged<Map> map, Tagged<JSObject> object) {
  return VisitJSObjectSubclass<JSObject, JSObject::FastBodyDescriptor>(map,
                                                                       object);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitJSApiObject(
    Tagged<Map> map, Tagged<JSObject> object) {
  return VisitJSObjectSubclass<JSObject,
                               JSAPIObjectWithEmbedderSlots::BodyDescriptor>(
      map, object);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitStruct(
    Tagged<Map> map, Tagged<HeapObject> object) {
  ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);
  int size = map->instance_size();
  visitor->template VisitMapPointerIfNeeded<VisitorId::kVisitStruct>(object);
  StructBodyDescriptor::IterateBody(map, object, size, visitor);
  return static_cast<ResultType>(size);
}

template <typename ResultType, typename ConcreteVisitor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitFreeSpace(
    Tagged<Map> map, Tagged<FreeSpace> object) {
  ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);
  visitor->template VisitMapPointerIfNeeded<VisitorId::kVisitFreeSpace>(object);
  return static_cast<ResultType>(object->size(kRelaxedLoad));
}

template <typename ResultType, typename ConcreteVisitor>
template <typename T, typename TBodyDescriptor>
ResultType HeapVisitor<ResultType, ConcreteVisitor>::VisitJSObjectSubclass(
    Tagged<Map> map, Tagged<T> object) {
  ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);
  visitor->template VisitMapPointerIfNeeded<VisitorId::kVisitJSObject>(object);
  const int size = TBodyDescriptor::SizeOf(map, object);
  const int used_size = map->UsedInstanceSize();
  DCHECK_LE(used_size, size);
  DCHECK_GE(used_size, JSObject::GetHeaderSize(map));
  // It is important to visit only the used field and ignore the slack fields
  // because the slack fields may be trimmed concurrently. For non-concurrent
  // visitors this merely is an optimization in that we only visit the actually
  // used fields.
  TBodyDescriptor::IterateBody(map, object, used_size, visitor);
  return size;
}

template <typename ResultType, typename ConcreteVisitor>
template <typename TSlot>
std::optional<Tagged<Object>>
HeapVisitor<ResultType, ConcreteVisitor>::GetObjectFilterReadOnlyAndSmiFast(
    TSlot slot) const {
  auto raw = slot.Relaxed_Load_Raw();
  // raw is either Tagged_t or Address depending on the slot type. Both can be
  // cast to Tagged_t for the fast check.
  if (FastInReadOnlySpaceOrSmallSmi(static_cast<Tagged_t>(raw))) {
    return std::nullopt;
  }
  return TSlot::RawToTagged(ObjectVisitorWithCageBases::cage_base(), raw);
}

template <typename ResultType, typename ConcreteVisitor>
ConcurrentHeapVisitor<ResultType, ConcreteVisitor>::ConcurrentHeapVisitor(
    Isolate* isolate)
    : HeapVisitor<ResultType, ConcreteVisitor>(isolate) {}

template <typename T>
struct ConcurrentVisitorCastHelper {
  static V8_INLINE Tagged<T> Cast(Tagged<HeapObject> object) {
    return T::cast(object);
  }
};

#define UNCHECKED_CAST(VisitorId, TypeName)                               \
  template <>                                                             \
  V8_INLINE Tagged<TypeName> ConcurrentVisitorCastHelper<TypeName>::Cast( \
      Tagged<HeapObject> object) {                                        \
    return TypeName::unchecked_cast(object);                              \
  }
SAFE_STRING_TRANSITION_SOURCES(UNCHECKED_CAST)
// Casts are also needed for unsafe ones for the initial dispatch in
// HeapVisitor.
UNSAFE_STRING_TRANSITION_SOURCES(UNCHECKED_CAST)
#undef UNCHECKED_CAST

template <typename ResultType, typename ConcreteVisitor>
template <typename T>
Tagged<T> ConcurrentHeapVisitor<ResultType, ConcreteVisitor>::Cast(
    Tagged<HeapObject> object) {
  if constexpr (ConcreteVisitor::EnableConcurrentVisitation()) {
    return ConcurrentVisitorCastHelper<T>::Cast(object);
  }
  return T::cast(object);
}

#define VISIT_AS_LOCKED_STRING(VisitorId, TypeName)                           \
  template <typename ResultType, typename ConcreteVisitor>                    \
  ResultType                                                                  \
      ConcurrentHeapVisitor<ResultType, ConcreteVisitor>::Visit##TypeName(    \
          Tagged<Map> map, Tagged<TypeName> object) {                         \
    if constexpr (ConcreteVisitor::EnableConcurrentVisitation()) {            \
      return VisitStringLocked(object);                                       \
    }                                                                         \
    return HeapVisitor<ResultType, ConcreteVisitor>::Visit##TypeName(map,     \
                                                                     object); \
  }

UNSAFE_STRING_TRANSITION_SOURCES(VISIT_AS_LOCKED_STRING)
#undef VISIT_AS_LOCKED_STRING

template <typename ResultType, typename ConcreteVisitor>
template <typename T>
ResultType
ConcurrentHeapVisitor<ResultType, ConcreteVisitor>::VisitStringLocked(
    Tagged<T> object) {
  ConcreteVisitor* visitor = static_cast<ConcreteVisitor*>(this);
  SharedObjectLockGuard guard(object);
  // The object has been locked. At this point shared read access is
  // guaranteed but we must re-read the map and check whether the string has
  // transitioned.
  Tagged<Map> map = object->map();
  int size;
  switch (map->visitor_id()) {
#define UNSAFE_STRING_TRANSITION_TARGET_CASE(VisitorIdType, TypeName)         \
  case kVisit##VisitorIdType:                                                 \
    visitor                                                                   \
        ->template VisitMapPointerIfNeeded<VisitorId::kVisit##VisitorIdType>( \
            object);                                                          \
    size = ObjectTraits<TypeName>::BodyDescriptor::SizeOf(map, object);       \
    ObjectTraits<TypeName>::BodyDescriptor::IterateBody(                      \
        map, TypeName::unchecked_cast(object), size, visitor);                \
    break;

    UNSAFE_STRING_TRANSITION_TARGETS(UNSAFE_STRING_TRANSITION_TARGET_CASE)
#undef UNSAFE_STRING_TRANSITION_TARGET_CASE
    default:
      UNREACHABLE();
  }
  return static_cast<ResultType>(size);
}

template <typename ConcreteVisitor>
NewSpaceVisitor<ConcreteVisitor>::NewSpaceVisitor(Isolate* isolate)
    : ConcurrentHeapVisitor<int, ConcreteVisitor>(isolate) {}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_OBJECTS_VISITING_INL_H_
