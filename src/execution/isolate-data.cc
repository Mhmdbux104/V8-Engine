// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/isolate-data.h"

#include "src/codegen/external-reference-encoder.h"

namespace v8 {
namespace internal {

void IsolateData::InitializeFastSlots(Isolate* isolate) {
  const RootsTable& r = roots();
  ExternalReferenceEncoder encoder(isolate);

#define BUILTIN_ENTRY(SlotIndex, Builtin_)                 \
  {                                                        \
    fast_slots_[SlotIndex] =                               \
        builtin_entry_table()[static_cast<int>(Builtin_)]; \
  }
#define ROOT(SlotIndex, RootIndex_, RootName)                   \
  {                                                             \
    STATIC_ASSERT(RootsTable::IsImmortalImmovable(RootIndex_)); \
    fast_slots_[SlotIndex] = r[RootIndex_];                     \
  }
#define EXTREF(SlotIndex, Name)                                              \
  {                                                                          \
    ExternalReferenceEncoder::Value v =                                      \
        encoder.Encode(ExternalReference::Name(isolate).address());          \
    DCHECK(!v.is_from_api());                                                \
    fast_slots_[SlotIndex] = external_reference_table()->address(v.index()); \
  }
#define NOP(...)
  ISOLATE_DATA_FAST_SLOT_LIST(BUILTIN_ENTRY, ROOT, EXTREF, NOP)
#undef NOP
#undef EXTREF
#undef ROOT
#undef BUILTIN_ENTRY
}

// static
base::Optional<int> IsolateData::TryGetFastBuiltinEntrySlotOffset(
    Builtin builtin) {
  switch (builtin) {
#define BUILTIN_ENTRY(SlotIndex, Builtin_) \
  case Builtin_:                           \
    return IsolateData::fast_slot_offset(SlotIndex);
#define NOP(...)
    ISOLATE_DATA_FAST_SLOT_LIST(BUILTIN_ENTRY, NOP, NOP, NOP)
#undef NOP
#undef BUILTIN_ENTRY
    default:
      return {};
  }
}

// static
base::Optional<int> IsolateData::TryGetFastRootSlotOffset(
    RootIndex root_index) {
  switch (root_index) {
#define ROOT(SlotIndex, RootIndex_, RootName) \
  case RootIndex_:                            \
    return IsolateData::fast_slot_offset(SlotIndex);
#define NOP(...)
    ISOLATE_DATA_FAST_SLOT_LIST(NOP, ROOT, NOP, NOP)
#undef NOP
#undef ROOT
    default:
      return {};
  }
}

// static
base::Optional<int> IsolateData::TryGetFastExternalReferenceSlotOffset(
    Isolate* isolate, const ExternalReference& ref) {
  const Address addr = ref.address();
#define EXTREF(SlotIndex, Name)                             \
  if (ExternalReference::Name(isolate).address() == addr) { \
    return IsolateData::fast_slot_offset(SlotIndex);        \
  } else  // NOLINT(readability/braces)
#define NOP(...)
  ISOLATE_DATA_FAST_SLOT_LIST(NOP, NOP, EXTREF, NOP)
#undef NOP
#undef EXTREF
  {
    return {};
  }
}

// static
int IsolateData::CanonicalizeRootRegisterOffset(Isolate* isolate, int offset) {
  if (offset < fast_slots_offset() ||
      offset >=
          fast_slots_offset() + kNumFastIsolateDataSlots * kSystemPointerSize) {
    return offset;
  }

  const int index = (offset - fast_slots_offset()) / kSystemPointerSize;
  ExternalReferenceEncoder encoder(isolate);
  switch (index) {
#define BUILTIN_ENTRY(SlotIndex, Builtin_) \
  case SlotIndex:                          \
    return BuiltinEntrySlotOffset(Builtin_);
#define ROOT(SlotIndex, RootIndex_, RootName) \
  case SlotIndex:                             \
    return root_slot_offset(RootIndex_);
#define EXTREF(SlotIndex, Name)                                     \
  case SlotIndex: {                                                 \
    ExternalReferenceEncoder::Value v =                             \
        encoder.Encode(ExternalReference::Name(isolate).address()); \
    DCHECK(!v.is_from_api());                                       \
    return external_reference_table_offset() +                      \
           ExternalReferenceTable::OffsetOfEntry(v.index());        \
  }
#define CUSTOM(SlotIndex, CamelName, LowerName) \
  case SlotIndex:                               \
    return offset;
#define NOP(...)
    ISOLATE_DATA_FAST_SLOT_LIST(BUILTIN_ENTRY, ROOT, EXTREF, CUSTOM)
#undef NOP
#undef CUSTOM
#undef EXTREF
#undef ROOT
#undef BUILTIN_ENTRY
  }
  UNREACHABLE();
}

}  // namespace internal
}  // namespace v8
