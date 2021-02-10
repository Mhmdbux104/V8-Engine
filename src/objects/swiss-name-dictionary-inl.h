// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_SWISS_NAME_DICTIONARY_INL_H_
#define V8_OBJECTS_SWISS_NAME_DICTIONARY_INL_H_

#include "src/base/macros.h"
#include "src/execution/isolate-utils-inl.h"
#include "src/heap/heap.h"
#include "src/objects/fixed-array-inl.h"
#include "src/objects/instance-type-inl.h"
#include "src/objects/js-collection-iterator.h"
#include "src/objects/objects-inl.h"
#include "src/objects/smi.h"
#include "src/objects/swiss-name-dictionary.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/swiss-name-dictionary-tq-inl.inc"

CAST_ACCESSOR(SwissNameDictionary)
OBJECT_CONSTRUCTORS_IMPL(SwissNameDictionary, HeapObject)

const ctrl_t* SwissNameDictionary::CtrlTable() {
  return reinterpret_cast<ctrl_t*>(
      field_address(CtrlTableStartOffset(Capacity())));
}

int SwissNameDictionary::Capacity() {
  return ReadField<int32_t>(CapacityOffset());
}

void SwissNameDictionary::SetCapacity(int capacity) {
  DCHECK(IsValidCapacity(capacity));

  WriteField(CapacityOffset(), capacity);
}

int SwissNameDictionary::NumberOfElements() {
  if (Capacity() > 0)
    return GetMetaTableField(kMetaTableElementCountOffset);
  else
    return 0;
}

int SwissNameDictionary::NumberOfDeletedElements() {
  if (Capacity() > 0)
    return GetMetaTableField(kMetaTableDeletedElementCountOffset);
  else
    return 0;
}

void SwissNameDictionary::SetNumberOfElements(int elements) {
  SetMetaTableField(kMetaTableElementCountOffset, elements);
}

void SwissNameDictionary::SetNumberOfDeletedElements(int deleted_elements) {
  SetMetaTableField(kMetaTableDeletedElementCountOffset, deleted_elements);
}

int SwissNameDictionary::UsedCapacity() {
  return NumberOfElements() + NumberOfDeletedElements();
}

// static
bool SwissNameDictionary::IsValidCapacity(int capacity) {
  return capacity == 0 || (capacity >= kInitialCapacity &&
                           // Must be power of 2.
                           ((capacity & (capacity - 1)) == 0));
}

// static
constexpr int SwissNameDictionary::DataTableSize(int capacity) {
  return capacity * kTaggedSize * kDataTableEntryCount;
}

// static
constexpr int SwissNameDictionary::CtrlTableSize(int capacity) {
  // Doing + |kGroupWidth| due to the copy of first group at the end of control
  // table.
  return (capacity + kGroupWidth) * kOneByteSize;
}

// static
constexpr int SwissNameDictionary::SizeFor(int capacity) {
  DCHECK(IsValidCapacity(capacity));
  return PropertyDetailsTableStartOffset(capacity) + capacity;
}

// We use 7/8th as maximum load factor for non-special cases.
// For 16-wide groups, that gives an average of two empty slots per group.
// Similar to Abseil's CapacityToGrowth.
// static
int SwissNameDictionary::MaxUsableCapacity(int capacity) {
  DCHECK(IsValidCapacity(capacity));

  if (Group::kWidth == 8 && capacity == 4) {
    // If the group size is 16 we can fully utilize capacity 4: There will be
    // enough kEmpty entries in the ctrl table.
    return 3;
  }
  return capacity - capacity / 8;
}

// Returns |at_least_space_for| * 8/7 for non-special cases. Similar to Abseil's
// GrowthToLowerboundCapacity.
// static
int SwissNameDictionary::CapacityFor(int at_least_space_for) {
  if (at_least_space_for == 0) {
    return 0;
  } else if (at_least_space_for < 4) {
    return 4;
  } else if (at_least_space_for == 4 && kGroupWidth == 16) {
    return 4;
  } else if (at_least_space_for == 4 && kGroupWidth == 8) {
    return 8;
  }

  int non_normalized = at_least_space_for + at_least_space_for / 7;
  return base::bits::RoundUpToPowerOfTwo32(non_normalized);
}

ByteArray SwissNameDictionary::GetMetaTable() {
  DCHECK_NE(Capacity(), 0);

  // fixme: double check getting isolate;
  IsolateRoot isolate = GetIsolateForPtrCompr(*this);
  // Fixme: Right function to load?
  Object obj = TaggedField<Object>::Relaxed_Load(isolate, *this,
                                                 MetaTablePointerOffset());
  return ByteArray::cast(obj);
}

void SwissNameDictionary::SetMetaTable(Object meta_table) {
  DCHECK(
      (meta_table.IsSmi() && Smi::ToInt(meta_table) == kNoMetaTableSentinel) ||
      meta_table.IsByteArray());

  // FIXME: right kind of store?
  TaggedField<Object>::store(*this, MetaTablePointerOffset(), meta_table);
}

void SwissNameDictionary::SetMetaTableField(int field_index, int value) {
  // If Capacity() == 0, we don't allocate a meta table.
  DCHECK_GT(Capacity(), 0);

  unsigned int max_value = Capacity() - 1;
  ByteArray meta_table = GetMetaTable();
  if (max_value <= std::numeric_limits<uint8_t>::max()) {
    SetMetaTableField<uint8_t>(meta_table, field_index, value);
  } else if (max_value <= std::numeric_limits<uint16_t>::max()) {
    SetMetaTableField<uint16_t>(meta_table, field_index, value);
  } else {
    SetMetaTableField<uint32_t>(meta_table, field_index, value);
  }
}

int SwissNameDictionary::GetMetaTableField(int field_index) {
  // If Capacity() == 0, we don't allocate a meta table.
  DCHECK_GT(Capacity(), 0);

  unsigned int max_value = Capacity() - 1;
  ByteArray meta_table = GetMetaTable();
  if (max_value <= std::numeric_limits<uint8_t>::max()) {
    return GetMetaTableField<uint8_t>(meta_table, field_index);
  } else if (max_value <= std::numeric_limits<uint16_t>::max()) {
    return GetMetaTableField<uint16_t>(meta_table, field_index);
  } else {
    return GetMetaTableField<uint32_t>(meta_table, field_index);
  }
}

// static
template <typename T>
void SwissNameDictionary::SetMetaTableField(ByteArray meta_table,
                                            int field_index, int value) {
  STATIC_ASSERT((std::is_same<T, uint8_t>::value) ||
                (std::is_same<T, uint16_t>::value) ||
                (std::is_same<T, uint32_t>::value));
  DCHECK_LE(value, std::numeric_limits<T>::max());
  DCHECK_LT(meta_table.GetDataStartAddress() + field_index * sizeof(T),
            meta_table.GetDataEndAddress());
  T* raw_data = reinterpret_cast<T*>(meta_table.GetDataStartAddress());
  raw_data[field_index] = value;
}

// static
template <typename T>
int SwissNameDictionary::GetMetaTableField(ByteArray meta_table,
                                           int field_index) {
  STATIC_ASSERT((std::is_same<T, uint8_t>::value) ||
                (std::is_same<T, uint16_t>::value) ||
                (std::is_same<T, uint32_t>::value));
  DCHECK_LT(meta_table.GetDataStartAddress() + field_index * sizeof(T),
            meta_table.GetDataEndAddress());
  T* raw_data = reinterpret_cast<T*>(meta_table.GetDataStartAddress());
  return raw_data[field_index];
}

constexpr int SwissNameDictionary::MetaTableSizePerEntryFor(int capacity) {
  DCHECK_NE(capacity, 0);
  DCHECK(IsValidCapacity(capacity));

  int max_value = capacity - 1;
  if (max_value <= std::numeric_limits<uint8_t>::max()) {
    return sizeof(uint8_t);
  } else if (max_value <= std::numeric_limits<uint16_t>::max()) {
    return sizeof(uint16_t);
  } else {
    return sizeof(uint32_t);
  }
}

constexpr int SwissNameDictionary::MetaTableSizeFor(int capacity) {
  DCHECK_NE(capacity, 0);
  DCHECK(IsValidCapacity(capacity));

  int per_entry_size = MetaTableSizePerEntryFor(capacity);

  // The enumeration table only needs to have as many slots as there can be
  // present + deleted entries in the hash table (= maximum load factor *
  // capactiy). Two more slots to store the number of present and deleted
  // entries.
  return per_entry_size * (MaxUsableCapacity(capacity) + 2);
}

template <typename LocalIsolate>
void SwissNameDictionary::Initialize(LocalIsolate* isolate,
                                     ByteArray meta_table, int capacity) {
  DCHECK(IsValidCapacity(capacity));
  DisallowHeapAllocation no_gc;
  ReadOnlyRoots roots(isolate);

  SetCapacity(capacity);
  SetHash(PropertyArray::kNoHashSentinel);

  ctrl_t* ctrl_table = const_cast<ctrl_t*>(CtrlTable());
  memset(ctrl_table, Ctrl::kEmpty, CtrlTableSize(capacity));

  MemsetTagged(RawField(DataTableStartOffset()), roots.the_hole_value(),
               capacity * kDataTableEntryCount);

  if (capacity == 0) {
    // This branch is only supposed to be used to create the canonical empty
    // version  and should not be used afterwards.
    DCHECK_EQ(kNullAddress, ReadOnlyRoots(isolate).at(
                                RootIndex::kEmptySwissPropertyDictionary));

    DCHECK(meta_table.is_null());
    SetMetaTable(Smi::FromInt(kNoMetaTableSentinel));
  } else {
    SetMetaTable(meta_table);

    SetNumberOfElements(0);
    SetNumberOfDeletedElements(0);

    // We leave the enumeration table uninitialized.
  }

  // We leave the PropertyDetails table uninitalized.
}

void SwissNameDictionary::SetHash(int hash) {
  WriteField(PrefixOffset(), hash);
}

int SwissNameDictionary::Hash() { return ReadField<int>(PrefixOffset()); }

// static
constexpr int SwissNameDictionary::MaxCapacity() {
  // FIXME insert proper  calculation.
  return 1000000;
}

// static
constexpr int SwissNameDictionary::PrefixOffset() {
  return HeapObject::kHeaderSize;
}

// static
constexpr int SwissNameDictionary::CapacityOffset() {
  return PrefixOffset() + sizeof(uint32_t);
}

// static
constexpr int SwissNameDictionary::MetaTablePointerOffset() {
  return CapacityOffset() + sizeof(int32_t);
}

// static
constexpr int SwissNameDictionary::DataTableStartOffset() {
  return MetaTablePointerOffset() + kTaggedSize;
}

// static
constexpr int SwissNameDictionary::DataTableEndOffset(int capacity) {
  return CtrlTableStartOffset(capacity);
}

// static
constexpr int SwissNameDictionary::CtrlTableStartOffset(int capacity) {
  return DataTableStartOffset() + DataTableSize(capacity);
}

// static
constexpr int SwissNameDictionary::PropertyDetailsTableStartOffset(
    int capacity) {
  return CtrlTableStartOffset(capacity) + CtrlTableSize(capacity);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_SWISS_NAME_DICTIONARY_INL_H_
