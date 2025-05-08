// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_NUMBER_STRING_CACHE_H_
#define V8_OBJECTS_NUMBER_STRING_CACHE_H_

#include <optional>

#include "src/common/globals.h"
#include "src/handles/maybe-handles.h"
#include "src/objects/fixed-array.h"
#include "src/objects/heap-object.h"
#include "src/objects/instance-type.h"
#include "src/objects/maybe-object.h"
#include "src/objects/objects.h"
#include "src/objects/smi.h"
#include "src/roots/roots.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8::internal {

V8_OBJECT struct NumberStringCacheEntry {
  UnalignedDoubleMember key_;
  TaggedMember<String> value_;
} V8_OBJECT_END;

V8_OBJECT class NumberStringCache : public HeapObjectLayout {
 public:
  using Header = HeapObjectLayout;
  using ElementT = NumberStringCacheEntry;
  static constexpr int kElementSize = sizeof(ElementT);

  static constexpr int kInitialNumberStringCacheSize = 256;

  // Maximal allowed length, in number of elements.
  static constexpr int kMaxCapacity = 0x4000;

  inline int AllocatedSize() const {
    return SizeFor(this->capacity(/*kAcquireLoad*/));
  }
  static inline constexpr int SizeFor(int length) {
    return OBJECT_POINTER_ALIGN(OffsetOfElementAt(length));
  }
  static inline constexpr int OffsetOfElementAt(int index) {
    return sizeof(Header) + kUInt32Size + index * kElementSize;
  }

  template <class IsolateT>
  static inline DirectHandle<NumberStringCache> New(
      IsolateT* isolate, int capacity,
      AllocationType allocation = AllocationType::kYoung);

  inline uint32_t capacity() const { return capacity_; }
  inline void set_capacity(uint32_t value) { capacity_ = value; }

  // Clears all entried in the table.
  inline void Clear(ReadOnlyRoots roots);

  // Returns entry index corresponding to given hash value.
  // If |out_is_occupied| is provided, sets the bool value to true if the
  // entry is occupied by some value, otherwise sets bool value to false.
  inline InternalIndex GetEntryIndex(ReadOnlyRoots roots, uint32_t hash,
                                     bool* out_is_occupied = nullptr) const;

  inline InternalIndex FindEntry(ReadOnlyRoots roots, Tagged<Number> number,
                                 uint32_t hash,
                                 bool* out_is_occupied = nullptr) const;
  inline InternalIndex FindEntry(ReadOnlyRoots roots, Tagged<Smi> number,
                                 uint32_t hash) const;
  inline InternalIndex FindEntry(ReadOnlyRoots roots, double number,
                                 uint32_t hash) const;

  enum KeyKind { kSmi, kDouble };
  struct KeyContents {
    KeyKind kind;
    union {
      Tagged<Smi> smi_value;
      double double_value;
    };
  };
  inline KeyContents GetKey(InternalIndex entry_index) const;
  inline Tagged<String> GetValue(InternalIndex entry_index) const;
  inline Tagged<String> GetRawValue(InternalIndex entry_index) const;

  inline void Set(Tagged<Number> number, Tagged<String> string, uint32_t hash);
  inline void Set(Tagged<Smi> number, Tagged<String> string, uint32_t hash);
  inline void Set(double number, Tagged<String> string, uint32_t hash);

  inline void Set(InternalIndex entry, Tagged<Number> number,
                  Tagged<String> string);
  inline void Set(InternalIndex entry, Tagged<Smi> number,
                  Tagged<String> string);
  inline void Set(InternalIndex entry, double number, Tagged<String> string);

  // Functions to get the hash of a number for the NumberStringCache.
  static inline uint32_t GetHash(Tagged<Smi> number);
  static inline uint32_t GetHash(Tagged<HeapNumber> number);
  static inline uint32_t GetHash(double number);

  inline InternalIndex HashToEntryIndex(uint32_t hash) const;

  DECL_PRINTER(NumberStringCache)
  DECL_VERIFIER(NumberStringCache)

  class BodyDescriptor;

 private:
  friend class CodeStubAssembler;

  static inline uint64_t EncodeSmiAsBits(Tagged<Smi> key);
  static inline uint32_t GetHashImpl(uint64_t bits);

  inline ElementT* begin() { return &values()[0]; }
  inline const ElementT* begin() const { return &values()[0]; }
  inline ElementT* end() { return &values()[capacity_]; }
  inline const ElementT* end() const { return &values()[capacity_]; }

  uint32_t capacity_;
#if TAGGED_SIZE_8_BYTES
  uint32_t optional_padding_;
#endif
  FLEXIBLE_ARRAY_MEMBER(ElementT, values);

} V8_OBJECT_END;

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_NUMBER_STRING_CACHE_H_
