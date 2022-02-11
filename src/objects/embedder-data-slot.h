// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_EMBEDDER_DATA_SLOT_H_
#define V8_OBJECTS_EMBEDDER_DATA_SLOT_H_

#include <utility>

#include "src/common/assert-scope.h"
#include "src/common/globals.h"
#include "src/objects/slots.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

class EmbedderDataArray;
class JSObject;
class Object;

// An EmbedderDataSlot instance describes a kEmbedderDataSlotSize field ("slot")
// holding an embedder data which may contain raw aligned pointer or a tagged
// pointer (smi or heap object).
// Its address() is the address of the slot.
// The slot's contents can be read and written using respective load_XX() and
// store_XX() methods.
// Storing heap object through this slot may require triggering write barriers
// so this operation must be done via static store_tagged() methods.
//
// When sandboxed external pointers are enabled, EmbedderDataSlots either
// contain a tagged value (Smi or HeapObject) or an external pointer, i.e. a
// left-shifted index into an external pointer table, which also looks like a
// Smi. That way, EmbedderDataSlots are only 32 bits large. Since Smis and
// external pointers are not distinguishable, it is up to the user to remember
// what kind of data was put into a slot. The only exception to this is
// Smi::zero, which also represents a nullptr external pointer. Due to that,
// whenever an external pointer is written into a slot, a new entry in the
// corresponding external pointer table is allocated, as the slot cannot know
// whether it already has an allocated entry. The external pointer table and
// the pointer tagging scheme help to ensure memory safety even if these slots
// are corrupted by an attacker.
#if defined(V8_SANDBOXED_EXTERNAL_POINTERS)
#define EMBEDDER_DATA_SLOT_BASE_DATA_TYPE uint32_t
static_assert(
    kExternalPointerIndexShift > 0,
    "Sandboxed external pointers must look like Smis for EmbedderDataSlots");
#else
#define EMBEDDER_DATA_SLOT_BASE_DATA_TYPE Address
#endif

class EmbedderDataSlot
    : public SlotBase<EmbedderDataSlot, EMBEDDER_DATA_SLOT_BASE_DATA_TYPE,
                      kTaggedSize> {
 public:
  using EmbedderDataSlotSnapshot = EMBEDDER_DATA_SLOT_BASE_DATA_TYPE;
  V8_INLINE static void PopulateEmbedderDataSnapshot(Map map,
                                                     JSObject js_object,
                                                     int entry_index,
                                                     EmbedderDataSlotSnapshot&);

  EmbedderDataSlot() : SlotBase(kNullAddress) {}
  V8_INLINE EmbedderDataSlot(EmbedderDataArray array, int entry_index);
  V8_INLINE EmbedderDataSlot(JSObject object, int embedder_field_index);
  V8_INLINE explicit EmbedderDataSlot(const EmbedderDataSlotSnapshot& snapshot);

#if defined(V8_TARGET_BIG_ENDIAN) && defined(V8_COMPRESS_POINTERS) && \
    !defined(V8_SANDBOXED_EXTERNAL_POINTERS)
  static constexpr int kTaggedPayloadOffset = kTaggedSize;
#else
  static constexpr int kTaggedPayloadOffset = 0;
#endif

#if defined(V8_COMPRESS_POINTERS) && !defined(V8_SANDBOXED_EXTERNAL_POINTERS)
  // The raw payload is located in the other "tagged" part of the full pointer
  // and cotains the upper part of aligned address. The raw part is not expected
  // to look like a tagged value.
  // When V8_SANDBOXED_EXTERNAL_POINTERS, slots are only 32 bits in size and so
  // this offset does not exist.
  static constexpr int kRawPayloadOffset = kTaggedSize - kTaggedPayloadOffset;
#endif
  static constexpr int kRequiredPtrAlignment = kSmiTagSize;

  V8_INLINE Object load_tagged() const;
  V8_INLINE void store_smi(Smi value);

  // Setting an arbitrary tagged value requires triggering a write barrier
  // which requires separate object and offset values, therefore these static
  // functions also has the target object parameter.
  static V8_INLINE void store_tagged(EmbedderDataArray array, int entry_index,
                                     Object value);
  static V8_INLINE void store_tagged(JSObject object, int embedder_field_index,
                                     Object value);

  // Tries to reinterpret the value as an aligned pointer and sets *out_result
  // to the pointer-like value. Note, that some Smis could still look like an
  // aligned pointers.
  // Returns true on success.
  // If sandboxed external pointers are enabled, calling this function when the
  // slot does not contain an external pointer might lead to a crash. Use
  // ToAlignedPointerSafe if unsure.
  V8_INLINE bool ToAlignedPointer(Isolate* isolate, void** out_result) const;

  // Same as ToAlignedPointer() but with a workaround for sandboxed external
  // pointers. When sandboxed external pointers are enabled, this method
  // doesn't crash when the raw part of the slot contains "undefined" instead
  // of a valid external table entry index (see
  // Factory::InitializeJSObjectBody() for details). Returns true if this slot
  // contains a valid external pointer, false otherwise.
  //
  // TODO(v8:10391) we could instead initialize the raw part to zero.
  //
  // Call this function if you are not sure whether the slot contains valid
  // external pointer or not.
  V8_INLINE bool ToAlignedPointerSafe(Isolate* isolate,
                                      void** out_result) const;

  // Returns true if the pointer was successfully stored or false it the pointer
  // was improperly aligned.
  V8_INLINE V8_WARN_UNUSED_RESULT bool store_aligned_pointer(Isolate* isolate,
                                                             void* ptr);

  // Opaque type used for storing raw embedder data.
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  using RawData = uint32_t;
#else
  using RawData = Address;
#endif

  // Used during serialization/deserialization.
  V8_INLINE RawData load_raw(Isolate* isolate,
                             const DisallowGarbageCollection& no_gc) const;
  V8_INLINE void store_raw(Isolate* isolate, RawData data,
                           const DisallowGarbageCollection& no_gc);

 private:
  // Stores given value to the embedder data slot in a concurrent-marker
  // friendly manner (tagged part of the slot is written atomically).
  V8_INLINE void gc_safe_store(Isolate* isolate, RawData value);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_EMBEDDER_DATA_SLOT_H_
