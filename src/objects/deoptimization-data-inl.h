// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_DEOPTIMIZATION_DATA_INL_H_
#define V8_OBJECTS_DEOPTIMIZATION_DATA_INL_H_

#include "src/common/ptr-compr-inl.h"
#include "src/objects/deoptimization-data.h"
#include "src/objects/fixed-array-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

OBJECT_CONSTRUCTORS_IMPL(DeoptimizationData, DeoptimizationData::Super)

CAST_ACCESSOR(DeoptimizationData)
CAST_ACCESSOR(DeoptimizationLiteralArray)
CAST_ACCESSOR(DeoptimizationFrameTranslation)

// static
template <class IsolateT>
Handle<DeoptimizationData> DeoptimizationData::New(IsolateT* isolate,
                                                   int deopt_entry_count,
                                                   AllocationType allocation) {
  // TODO: Distinguish between the 'empty' marker which is used for the case:
  //   if (deopt_count == 0 && !info->is_osr())
  // and a DeoptData with capacity == 0 (but which may still hold other relevant
  // infos).
  const int capacity = LengthFor(deopt_entry_count);
  CHECK_LE(capacity, kMaxCapacity);

  if (V8_UNLIKELY(capacity == 0)) {
    return isolate->factory()->empty_deoptimization_data();
  }

  base::Optional<DisallowGarbageCollection> no_gc;
  Handle<DeoptimizationData> result = Handle<DeoptimizationData>::cast(
      Allocate(isolate, capacity, &no_gc, allocation));
  ReadOnlyRoots roots{isolate};
  // Initialize all extra slots (besides capacity) to Smi::zero().
  const int extra_header_slots =
      (Shape::kHeaderSize - Shape::kCapacityOffset) / kTaggedSize - 1;
  MemsetTagged(result->RawField(kCapacityOffset + kTaggedSize), Smi::zero(),
               extra_header_slots);
  MemsetTagged(result->RawFieldOfFirstElement(), roots.undefined_value(),
               capacity);
  return result;
}

#define DEFINE_DEOPT_ELEMENT_ACCESSORS(name, type)                  \
  type DeoptimizationData::name() const {                           \
    return TaggedField<type, Shape::k##name##Offset>::load(*this);  \
  }                                                                 \
  void DeoptimizationData::Set##name(type value) {                  \
    TaggedField<type, Shape::k##name##Offset>::store(*this, value); \
    CONDITIONAL_WRITE_BARRIER(*this, Shape::k##name##Offset, value, \
                              UPDATE_WRITE_BARRIER);                \
  }

#define DEFINE_DEOPT_ENTRY_ACCESSORS(name, type)                \
  type DeoptimizationData::name(int i) const {                  \
    return type::cast(get(IndexForEntry(i) + k##name##Offset)); \
  }                                                             \
  void DeoptimizationData::Set##name(int i, type value) {       \
    set(IndexForEntry(i) + k##name##Offset, value);             \
  }

DEFINE_DEOPT_ELEMENT_ACCESSORS(FrameTranslation,
                               Tagged<DeoptimizationFrameTranslation>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(InlinedFunctionCount, Tagged<Smi>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(LiteralArray, Tagged<DeoptimizationLiteralArray>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(OsrBytecodeOffset, Tagged<Smi>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(OsrPcOffset, Tagged<Smi>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(OptimizationId, Tagged<Smi>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(SharedFunctionInfo, Tagged<Object>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(InliningPositions,
                               Tagged<PodArray<InliningPosition>>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(DeoptExitStart, Tagged<Smi>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(EagerDeoptCount, Tagged<Smi>)
DEFINE_DEOPT_ELEMENT_ACCESSORS(LazyDeoptCount, Tagged<Smi>)

DEFINE_DEOPT_ENTRY_ACCESSORS(BytecodeOffsetRaw, Tagged<Smi>)
DEFINE_DEOPT_ENTRY_ACCESSORS(TranslationIndex, Tagged<Smi>)
DEFINE_DEOPT_ENTRY_ACCESSORS(Pc, Tagged<Smi>)
#ifdef DEBUG
DEFINE_DEOPT_ENTRY_ACCESSORS(NodeId, Tagged<Smi>)
#endif  // DEBUG

#undef DEFINE_DEOPT_ELEMENT_ACCESSORS
#undef DEFINE_DEOPT_ENTRY_ACCESSORS

BytecodeOffset DeoptimizationData::GetBytecodeOffsetOrBuiltinContinuationId(
    int i) const {
  return BytecodeOffset(BytecodeOffsetRaw(i).value());
}

void DeoptimizationData::SetBytecodeOffset(int i, BytecodeOffset value) {
  SetBytecodeOffsetRaw(i, Smi::FromInt(value.ToInt()));
}

int DeoptimizationData::DeoptCount() const {
  DCHECK(IsAligned(length(), kDeoptEntrySize));
  return length() / kDeoptEntrySize;
}

inline DeoptimizationLiteralArray::DeoptimizationLiteralArray(Address ptr)
    : WeakFixedArray(ptr) {
  // No type check is possible beyond that for WeakFixedArray.
}

inline Tagged<Object> DeoptimizationLiteralArray::get(int index) const {
  return get(GetPtrComprCageBase(*this), index);
}

inline Tagged<Object> DeoptimizationLiteralArray::get(
    PtrComprCageBase cage_base, int index) const {
  MaybeObject maybe = WeakFixedArray::get(index);

  // Slots in the DeoptimizationLiteralArray should only be cleared when there
  // is no possible code path that could need that slot. This works because the
  // weakly-held deoptimization literals are basically local variables that
  // TurboFan has decided not to keep on the stack. Thus, if the deoptimization
  // literal goes away, then whatever code needed it should be unreachable. The
  // exception is currently running InstructionStream: in that case, the
  // deoptimization literals array might be the only thing keeping the target
  // object alive. Thus, when a InstructionStream is running, we strongly mark
  // all of its deoptimization literals.
  CHECK(!maybe.IsCleared());

  return maybe.GetHeapObjectOrSmi();
}

inline MaybeObject DeoptimizationLiteralArray::get_raw(int index) const {
  return WeakFixedArray::get(index);
}

inline void DeoptimizationLiteralArray::set(int index, Tagged<Object> value) {
  MaybeObject maybe = MaybeObject::FromObject(value);
  if (Code::IsWeakObjectInDeoptimizationLiteralArray(value)) {
    maybe = MaybeObject::MakeWeak(maybe);
  }
  WeakFixedArray::set(index, maybe);
}

inline DeoptimizationFrameTranslation::DeoptimizationFrameTranslation(
    Address ptr)
    : ByteArray(ptr) {}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_DEOPTIMIZATION_DATA_INL_H_
