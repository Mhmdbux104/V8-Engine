// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_SWISS_NAME_DICTIONARY_INL_H_
#define V8_OBJECTS_SWISS_NAME_DICTIONARY_INL_H_

#include <algorithm>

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

const swiss_table::ctrl_t* SwissNameDictionary::CtrlTable() {
  return reinterpret_cast<ctrl_t*>(
      field_address(CtrlTableStartOffset(Capacity())));
}

uint8_t* SwissNameDictionary::PropertyDetailsTable() {
  return reinterpret_cast<uint8_t*>(
      field_address(PropertyDetailsTableStartOffset(Capacity())));
}

int SwissNameDictionary::Capacity() {
  return ReadField<int32_t>(CapacityOffset());
}

void SwissNameDictionary::SetCapacity(int capacity) {
  DCHECK(IsValidCapacity(capacity));

  WriteField(CapacityOffset(), capacity);
}

int SwissNameDictionary::NumberOfElements() {
  return GetMetaTableField(kMetaTableElementCountOffset);
}

int SwissNameDictionary::NumberOfDeletedElements() {
  return GetMetaTableField(kMetaTableDeletedElementCountOffset);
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
constexpr bool SwissNameDictionary::IsValidCapacity(int capacity) {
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
  CONSTEXPR_DCHECK(IsValidCapacity(capacity));
  return PropertyDetailsTableStartOffset(capacity) + capacity;
}

// We use 7/8th as maximum load factor for non-special cases.
// For 16-wide groups, that gives an average of two empty slots per group.
// Similar to Abseil's CapacityToGrowth.
// static
constexpr int SwissNameDictionary::MaxUsableCapacity(int capacity) {
  CONSTEXPR_DCHECK(IsValidCapacity(capacity));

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
  if (at_least_space_for <= 4) {
    if (at_least_space_for == 0) {
      return 0;
    } else if (at_least_space_for < 4) {
      return 4;
    } else if (kGroupWidth == 16) {
      DCHECK_EQ(4, at_least_space_for);
      return 4;
    } else if (kGroupWidth == 8) {
      DCHECK_EQ(4, at_least_space_for);
      return 8;
    }
  }

  int non_normalized = at_least_space_for + at_least_space_for / 7;
  return base::bits::RoundUpToPowerOfTwo32(non_normalized);
}

int SwissNameDictionary::BucketForEnumerationIndex(int enumeration_index) {
  DCHECK_LT(enumeration_index, UsedCapacity());
  return GetMetaTableField(kMetaTableEnumerationTableStartOffset +
                           enumeration_index);
}

void SwissNameDictionary::SetEnumerationTableMapping(int enumeration_index,
                                                     int bucket_index) {
  DCHECK_LT(enumeration_index, UsedCapacity());
  DCHECK_LT(bucket_index, Capacity());
  DCHECK(IsFull(GetCtrl(bucket_index)));

  SetMetaTableField(kMetaTableEnumerationTableStartOffset + enumeration_index,
                    bucket_index);
}

template <typename LocalIsolate>
InternalIndex SwissNameDictionary::FindEntry(LocalIsolate* isolate,
                                             Object key) {
  uint32_t hash;
  if (!CanBePresentKey(isolate, key, &hash)) return InternalIndex::NotFound();

  const ctrl_t* ctrl = CtrlTable();
  auto seq = probe(hash, Capacity());
  while (true) {
    Group g{ctrl + seq.offset()};
    for (int i : g.Match(H2(hash))) {
      int candidate_index = seq.offset(i);
      Object candidate_key = KeyAt(candidate_index);
      // FIXME: This is name dictionary specific!
      if (candidate_key == key) return InternalIndex(candidate_index);
    }
    if (g.MatchEmpty()) return InternalIndex::NotFound();

    seq.next();

    // FIXME: comment
    DCHECK_LT(seq.index(), Capacity());
  }
}

template <typename LocalIsolate>
InternalIndex SwissNameDictionary::FindEntry(LocalIsolate* isolate,
                                             Handle<Object> key) {
  return FindEntry(isolate, *key);
}

// static
template <typename LocalIsolate>
inline bool SwissNameDictionary::CanBePresentKey(LocalIsolate* isolate,
                                                 Object key,
                                                 uint32_t* hash_out) {
  // This special cases for Smi, so that we avoid the HandleScope
  // creation below.
  if (key.IsSmi()) {
    uint32_t hash = ComputeUnseededHash(Smi::ToInt(key));
    *hash_out = hash & Smi::kMaxValue;
    return true;
  } else {
    // FIXME: The line below, where we a HandleScope is taken from
    // OrderedNameDictionary. What is it good for, I don't see any handles being
    // created? I removed this for now because HandleScope doesn't take a
    // LocalIsolate, but I had to abstract this function over the isolate type.
    // HandleScope scope(isolate);
    Object hash = key.GetHash();
    // If the object does not have an identity hash, it was never used as a key.
    if (hash.IsUndefined(isolate)) return false;
    *hash_out = static_cast<uint32_t>(Smi::ToInt(hash));
    return true;
  }
}

Object SwissNameDictionary::LoadFromDataTable(int index, int data_offset) {
  IsolateRoot isolate = GetIsolateForPtrCompr(*this);
  int overall_offset =
      DataTableStartOffset() +
      (index * kDataTableEntryCount + data_offset) * kTaggedSize;
  return TaggedField<Object>::load(isolate, *this, overall_offset);
}

void SwissNameDictionary::StoreToDataTable(int index, int data_offset,
                                           Object data) {
  DCHECK_LT(index, Capacity());

  int offset = DataTableStartOffset() +
               (index * kDataTableEntryCount + data_offset) * kTaggedSize;

  // FIXME: taken from FixedArray::set, right storing function?
  // TaggedField<Object>::store doesn't seem to set the write barrier.
  RELAXED_WRITE_FIELD(*this, offset, data);
  WRITE_BARRIER(*this, offset, data);
}

void SwissNameDictionary::ValueAtPut(int index, Object value) {
  DCHECK(!value.IsTheHole());
  SetValue(index, value);
}

void SwissNameDictionary::ValueAtPut(InternalIndex index, Object value) {
  SetValue(index.as_int(), value);
}

void SwissNameDictionary::SetValue(int index, Object value) {
  // This is also used for deleting, thus |value| may be the hole.
  StoreToDataTable(index, kDataTableValueEntryIndex, value);
}

void SwissNameDictionary::SetKey(int index, Object key) {
  // This is also used for deleting, thus |key| may be the hole.
  StoreToDataTable(index, kDataTableKeyEntryIndex, key);
}

void SwissNameDictionary::DetailsAtPut(int index, PropertyDetails details) {
  uint8_t encoded_details = details.ToByte();
  PropertyDetailsTable()[index] = encoded_details;
}

void SwissNameDictionary::DetailsAtPut(InternalIndex index,
                                       PropertyDetails details) {
  DetailsAtPut(index.as_int(), details);
}

Object SwissNameDictionary::KeyAt(int index) {
  return LoadFromDataTable(index, kDataTableKeyEntryIndex);
}

Object SwissNameDictionary::KeyAt(InternalIndex index) {
  return KeyAt(index.as_int());
}

Name SwissNameDictionary::NameAt(InternalIndex index) {
  return Name::cast(KeyAt(index));
}

// This version can be called on empty buckets.
Object SwissNameDictionary::ValueAtRaw(int index) {
  return LoadFromDataTable(index, kDataTableValueEntryIndex);
}

Object SwissNameDictionary::ValueAt(InternalIndex index) {
  DCHECK(IsFull(GetCtrl(index.as_int())));
  return ValueAtRaw(index.as_int());
}

PropertyDetails SwissNameDictionary::DetailsAt(int index) {
  DCHECK(IsFull(GetCtrl(index)));
  uint8_t encoded_details = PropertyDetailsTable()[index];
  return PropertyDetails::FromByte(encoded_details);
}

PropertyDetails SwissNameDictionary::DetailsAt(InternalIndex index) {
  DCHECK(IsFull(GetCtrl(index.as_int())));
  return DetailsAt(index.as_int());
}

swiss_table::ctrl_t SwissNameDictionary::GetCtrl(int index) {
  DCHECK_LT(index, Capacity());
  return CtrlTable()[index];
}

void SwissNameDictionary::SetCtrl(int index, ctrl_t h) {
  int capacity = Capacity();
  DCHECK_LT(index, capacity);

  ctrl_t* ctrl =
      reinterpret_cast<ctrl_t*>(field_address(CtrlTableStartOffset(capacity)));

  ctrl[index] = h;

  // The ctrl table contains a copy of the first group (i.e., the group starting
  // at index 0) after the first |capacity| entries of the ctrl table. This
  // means that the ctrl table always has size |capacity| + |kGroupWidth|.
  // However, note that we may have |capacity| < |kGroupWidth|. For example, if
  // Capacity() == 8 and |kGroupWidth| == 16, then ctrl[0] is copied to ctrl[8],
  // ctrl[1] to ctrl[9], etc. In this case, ctrl[16] to ctrl[23] remain unused,
  // which means that their values are always Ctrl::kEmpty.
  // We achieve the necessary copying without branching here using some bit
  // magic: We set {copy_index = index} in those cases where we don't actually
  // have to perform a copy (meaning that we just repeat the {ctrl[index] = h}
  // from above). If we do need to do some actual copying, we set {copy_index =
  // Capacity() + index}.

  int mask = capacity - 1;
  int copy_index =
      ((index - Group::kWidth) & mask) + 1 + ((Group::kWidth - 1) & mask);
  DCHECK_IMPLIES(index < static_cast<int>(Group::kWidth),
                 copy_index == capacity + index);
  DCHECK_IMPLIES(index >= static_cast<int>(Group::kWidth), copy_index == index);
  ctrl[copy_index] = h;
}

void SwissNameDictionary::SetMetaTableField(int field_index, int value) {
  // The largest possible value we ever have to store in the enumeration table
  // part of the meta table is the index of the last bucket of the table, which
  // has value Capacity() - 1.
  // The largest possible value we ever have to store for the number of present
  // or deleted entries is MaxUsableCapacity(Capacity()), which is guaranteed to
  // be smaller than Capacity(). Therefore, we can use Capacity() - 1 again to
  // calculate the maximum value.
  // There is only one exception to the last statment, in which case
  // MaxUsableCapacity(Capacity()) is equal to Capacity(): If Capacity() <=
  // kGroupWidth / 2 (meaning capacities less than or equal to either 4 or 8,
  // depending on the value of kGroupWidth), we have
  // MaxUsableCapacity(Capacity()) == Capacity(). However, we don't need special
  // handling for this case because the values 4 and 8 always fit into a single
  // byte anyway.
  // The std::max is used to ensure that Capacity() == 0 yields |max_value| ==
  // 0.
  unsigned int max_value = std::max(Capacity() - 1, 0);
#if DEBUG
  unsigned int max_value_exact =
      std::max(Capacity() - 1, MaxUsableCapacity(Capacity()));
  DCHECK(max_value_exact == max_value ||
         (max_value <= kMax1ByteMetaTableEntrySize &&
          max_value_exact <= kMax1ByteMetaTableEntrySize));
#endif

  ByteArray meta_table = this->meta_table();
  if (max_value <= kMax1ByteMetaTableEntrySize) {
    SetMetaTableField<uint8_t>(meta_table, field_index, value);
  } else if (max_value <= kMax2ByteMetaTableEntrySize) {
    SetMetaTableField<uint16_t>(meta_table, field_index, value);
  } else {
    SetMetaTableField<uint32_t>(meta_table, field_index, value);
  }
}

int SwissNameDictionary::GetMetaTableField(int field_index) {
  // Same rationale for calculating |max_value| as in SetMetaTableField.
  unsigned int max_value = std::max(0, Capacity() - 1);
#if DEBUG
  unsigned int max_value_exact =
      std::max(Capacity() - 1, MaxUsableCapacity(Capacity()));
  DCHECK(max_value_exact == max_value ||
         (max_value <= kMax1ByteMetaTableEntrySize &&
          max_value_exact <= kMax1ByteMetaTableEntrySize));
#endif

  ByteArray meta_table = this->meta_table();
  if (max_value <= kMax1ByteMetaTableEntrySize) {
    return GetMetaTableField<uint8_t>(meta_table, field_index);
  } else if (max_value <= kMax2ByteMetaTableEntrySize) {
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
  CONSTEXPR_DCHECK(IsValidCapacity(capacity));

  // Same rationale for calculating |max_value| as in SetMetaTableField.
  int max_value = capacity - 1;
#if DEBUG && V8_HAS_CXX14_CONSTEXPR
  // If V8_HAS_CXX14_CONSTEXPR doesn't hold, the CONSTEXPR_DCHECK is expanded to
  // nothing, which would make |max_value_exact| an unused variable.
  int max_value_exact = std::max(capacity - 1, MaxUsableCapacity(capacity));
  CONSTEXPR_DCHECK(max_value_exact == max_value ||
                   (max_value <= kMax1ByteMetaTableEntrySize &&
                    max_value_exact <= kMax1ByteMetaTableEntrySize));
#endif

  if (max_value <= kMax1ByteMetaTableEntrySize) {
    return sizeof(uint8_t);
  } else if (max_value <= kMax2ByteMetaTableEntrySize) {
    return sizeof(uint16_t);
  } else {
    return sizeof(uint32_t);
  }
}

constexpr int SwissNameDictionary::MetaTableSizeFor(int capacity) {
  CONSTEXPR_DCHECK(IsValidCapacity(capacity));

  int per_entry_size = MetaTableSizePerEntryFor(capacity);

  // The enumeration table only needs to have as many slots as there can be
  // present + deleted entries in the hash table (= maximum load factor *
  // capactiy). Two more slots to store the number of present and deleted
  // entries.
  return per_entry_size * (MaxUsableCapacity(capacity) + 2);
}

bool SwissNameDictionary::IsKey(ReadOnlyRoots roots, Object key_candidate) {
  return key_candidate != roots.the_hole_value();
}

bool SwissNameDictionary::ToKey(ReadOnlyRoots roots, int index,
                                Object* out_key) {
  Object k = KeyAt(index);
  if (!IsKey(roots, k)) return false;
  *out_key = k;
  return true;
}

bool SwissNameDictionary::ToKey(ReadOnlyRoots roots, InternalIndex index,
                                Object* out_key) {
  return ToKey(roots, index.as_int(), out_key);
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

  set_meta_table(meta_table);

  SetNumberOfElements(0);
  SetNumberOfDeletedElements(0);

  // We leave the enumeration table PropertyDetails table and uninitialized.
}

SwissNameDictionary::IndexIterator::IndexIterator(
    Handle<SwissNameDictionary>& dict, int start)
    : enum_index_{start}, dict_{dict} {
  if (dict.is_null()) {
    used_capacity_ = 0;
  } else {
    used_capacity_ = dict->UsedCapacity();
  }
}

SwissNameDictionary::IndexIterator&
SwissNameDictionary::IndexIterator::operator++() {
  DCHECK_LT(enum_index_, used_capacity_);
  ++enum_index_;
  return *this;
}

bool SwissNameDictionary::IndexIterator::operator==(
    const SwissNameDictionary::IndexIterator& b) const {
  DCHECK_LE(enum_index_, used_capacity_);
  DCHECK_LE(b.enum_index_, used_capacity_);
  DCHECK(dict_.equals(b.dict_));

  return this->enum_index_ == b.enum_index_;
}

bool SwissNameDictionary::IndexIterator::operator!=(
    const IndexIterator& b) const {
  return !(*this == b);
}

InternalIndex SwissNameDictionary::IndexIterator::operator*() {
  DCHECK_LE(enum_index_, used_capacity_);

  if (enum_index_ == used_capacity_) return InternalIndex::NotFound();

  return InternalIndex(dict_->BucketForEnumerationIndex(enum_index_));
}

SwissNameDictionary::IndexIterable::IndexIterable(
    Handle<SwissNameDictionary> dict)
    : dict_{dict} {}

SwissNameDictionary::IndexIterator SwissNameDictionary::IndexIterable::begin() {
  return IndexIterator(dict_, 0);
}

SwissNameDictionary::IndexIterator SwissNameDictionary::IndexIterable::end() {
  if (dict_.is_null()) {
    return IndexIterator(dict_, 0);
  } else {
    return IndexIterator(dict_, dict_->UsedCapacity());
  }
}

SwissNameDictionary::IndexIterable
SwissNameDictionary::IterateEntriesOrdered() {
  Isolate* isolate;
  // If we are supposed to iterate the empty dictionary, we can't get the
  // isolate this way, which we would need to create a handle.
  if (GetIsolateFromHeapObject(*this, &isolate)) {
    return IndexIterable(handle(*this, isolate));
  } else {
    DCHECK_EQ(this->Capacity(), 0);
    return IndexIterable(Handle<SwissNameDictionary>::null());
  }
}

SwissNameDictionary::IndexIterable SwissNameDictionary::IterateEntries() {
  return IterateEntriesOrdered();
}

void SwissNameDictionary::SetHash(int32_t hash) {
  WriteField(PrefixOffset(), hash);
}

int SwissNameDictionary::Hash() { return ReadField<int32_t>(PrefixOffset()); }

// static
constexpr int SwissNameDictionary::MaxCapacity() {
  int const_size =
      DataTableStartOffset() + ByteArray::kHeaderSize +
      // Size for present and deleted element count at max capacity:
      2 * sizeof(uint32_t);
  int per_entry_size =
      // size of data table entries:
      kDataTableEntryCount * kTaggedSize +
      // ctrl table entry size:
      kOneByteSize +
      // PropertyDetails table entry size:
      kOneByteSize +
      // Enumeration table entry size at maximum capacity:
      sizeof(uint32_t);

  int result = (FixedArray::kMaxSize - const_size) / per_entry_size;
  CONSTEXPR_DCHECK(result <= Smi::kMaxValue);

  return result;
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

// static
bool SwissNameDictionary::IsEmpty(ctrl_t c) { return c == Ctrl::kEmpty; }

// static
bool SwissNameDictionary::IsFull(ctrl_t c) {
  STATIC_ASSERT(Ctrl::kEmpty < 0 && Ctrl::kDeleted < 0 && Ctrl::kSentinel < 0);
  return c >= 0;
}

// static
bool SwissNameDictionary::IsDeleted(ctrl_t c) { return c == Ctrl::kDeleted; }

// static
bool SwissNameDictionary::IsEmptyOrDeleted(ctrl_t c) {
  STATIC_ASSERT(Ctrl::kDeleted < Ctrl::kSentinel &&
                Ctrl::kEmpty < Ctrl::kSentinel && Ctrl::kSentinel < 0);
  return c < Ctrl::kSentinel;
}

// static
swiss_table::ProbeSequence<SwissNameDictionary::kGroupWidth>
SwissNameDictionary::probe(uint32_t hash, int capacity) {
  // If |capacity| is 0, we must produce 1 here, such that the - 1 below
  // yields 0, which is the correct modulo mask for a table of capacity 0.
  int non_zero_capacity = capacity | (capacity == 0);
  return swiss_table::ProbeSequence<SwissNameDictionary::kGroupWidth>(
      H1(hash), static_cast<uint32_t>(non_zero_capacity - 1));
}

// static
uint32_t SwissNameDictionary::H1(uint32_t hash) { return (hash >> kH2Bits); }

// static
swiss_table::ctrl_t SwissNameDictionary::H2(uint32_t hash) {
  return hash & ((1 << kH2Bits) - 1);
}

ACCESSORS_CHECKED2(SwissNameDictionary, meta_table, ByteArray,
                   MetaTablePointerOffset(), true,
                   value.length() >= kMetaTableEnumerationTableStartOffset)

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_SWISS_NAME_DICTIONARY_INL_H_
