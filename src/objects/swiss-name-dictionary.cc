// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Only including the -inl.h file directly makes the linter complain.
#include "src/objects/swiss-name-dictionary.h"

#include "src/objects/swiss-name-dictionary-inl.h"

namespace v8 {
namespace internal {

// static
Handle<SwissNameDictionary> SwissNameDictionary::DeleteEntry(
    Isolate* isolate, Handle<SwissNameDictionary> table, InternalIndex entry) {
  DCHECK_LT(entry.as_int(), table->Capacity());
  DCHECK(IsFull(table->GetCtrl(entry.as_int())));

  int i = entry.as_int();

  table->SetCtrl(i, Ctrl::kDeleted);
  table->ClearDataTableEntry(isolate, i);
  // We leave the PropertyDetails unchanged because they are not relevant for
  // GC.

  int nof = table->NumberOfElements();
  table->SetNumberOfElements(nof - 1);
  int nod = table->NumberOfDeletedElements();
  table->SetNumberOfDeletedElements(nod + 1);

  // FIXME: abseil does not shrink on deletion, but OrderedNameDictioanry does.
  // Abseil may remove deleted elements on insertion, though. Leave a TODO here
  // saying that we should investigate further what to do here?
  return Shrink(isolate, table);
}

// static
template <typename LocalIsolate>
Handle<SwissNameDictionary> SwissNameDictionary::Rehash(
    LocalIsolate* isolate, Handle<SwissNameDictionary> table,
    int new_capacity) {
  DCHECK(IsValidCapacity(new_capacity));
  DCHECK_LE(table->NumberOfElements(), MaxUsableCapacity(new_capacity));
  ReadOnlyRoots roots(isolate);

  Handle<SwissNameDictionary> new_table =
      isolate->factory()->NewSwissNameDictionaryWithCapacity(
          new_capacity, Heap::InYoungGeneration(*table) ? AllocationType::kYoung
                                                        : AllocationType::kOld);

  DisallowHeapAllocation no_gc;

  int new_enum_index = 0;
  new_table->SetNumberOfElements(table->NumberOfElements());
  for (int enum_index = 0; enum_index < table->UsedCapacity(); ++enum_index) {
    int entry = table->EntryForEnumerationIndex(enum_index);

    Object key;

    if (table->ToKey(roots, entry, &key)) {
      Object value = table->ValueAtRaw(entry);
      PropertyDetails details = table->DetailsAt(entry);

      int new_entry = new_table->AddInternal(Name::cast(key), value, details);

      new_table->SetEntryForEnumerationIndex(new_enum_index, new_entry);
      ++new_enum_index;
    }
  }

  new_table->SetHash(table->Hash());
  return new_table;
}

bool SwissNameDictionary::DebugEquals(SwissNameDictionary other) {
  if (Capacity() != other.Capacity() ||
      NumberOfElements() != other.NumberOfElements() ||
      NumberOfDeletedElements() != other.NumberOfDeletedElements())
    return false;

  for (int i = 0; i < Capacity() + kGroupWidth; i++) {
    if (CtrlTable()[i] != other.CtrlTable()[i]) return false;

    if (i < Capacity()) {
      if (ValueAtRaw(i).ptr() != other.ValueAtRaw(i).ptr()) return false;
    }

    if (i < UsedCapacity()) {
      if (EntryForEnumerationIndex(i) != other.EntryForEnumerationIndex(i))
        return false;
    }
  }

  return true;
}

// static
Handle<SwissNameDictionary> SwissNameDictionary::DebugShallowCopy(
    Isolate* isolate, Handle<SwissNameDictionary> table) {
  if (table->Capacity() == 0) {
    return table;
  }

  int capacity = table->Capacity();
  int used_capacity = table->UsedCapacity();

  Handle<SwissNameDictionary> new_table =
      isolate->factory()->NewSwissNameDictionaryWithCapacity(
          table->Capacity(), AllocationType::kYoung);
  ByteArray original_meta_table = table->meta_table();
  ByteArray new_meta_table = new_table->meta_table();

  void* original_start =
      reinterpret_cast<void*>(table->field_address(PrefixOffset()));
  void* new_table_start =
      reinterpret_cast<void*>(new_table->field_address(PrefixOffset()));
  size_t size_until_end_ctrl_table = PropertyDetailsTableStartOffset(capacity);

  // Can't just memcopy the whole table, due to some memory being
  // un-initialized. Up to and including ctrl table, everything is initialized.
  // This overwrties the meta table pointer, which we must restore later.
  MemCopy(new_table_start, original_start, size_until_end_ctrl_table);

  // PropertyDetails table may contain uninitialized data for unused slots.
  for (int i = 0; i < capacity; ++i) {
    if (IsFull(table->GetCtrl(i))) {
      new_table->DetailsAtPut(i, table->DetailsAt(i));
    }
  }

  new_table->set_meta_table(new_meta_table);

  // Meta table is only initialized for the first 2 + UsedCapacity() entries,
  // where size of each entry depends on table capacity.
  int size_per_meta_table_entry = MetaTableSizePerEntryFor(capacity);
  int enumeration_table_used_bytes =
      (2 + used_capacity) * size_per_meta_table_entry;
  new_meta_table.copy_in(0, original_meta_table.GetDataStartAddress(),
                         enumeration_table_used_bytes);

  return new_table;
}

// static
Handle<SwissNameDictionary> SwissNameDictionary::Shrink(
    Isolate* isolate, Handle<SwissNameDictionary> table) {
  // FIXME: Is this the right algorithm for deciding when to shrink? The logic
  // used here is the one from OrderedNameDictionary (which is also very similar
  // to that of NameDictionary), not Abseil. Leave TODO here regarding that?
  // FIXME: Abseil uses in-place rehashing when dealing with deleted
  // elements, whereas we always allocate a new table here. Add note/TODO about
  // that?
  int nof = table->NumberOfElements();
  int capacity = table->Capacity();
  if (nof >= (capacity >> 2)) return table;
  int new_capacity = std::max(capacity / 2, kInitialCapacity);
  return Rehash(isolate, table, new_capacity);
}

// FIXME. This is horrible.
void SwissNameDictionary::RehashInplace(Isolate* isolate) {
  DisallowHeapAllocation no_gc;

  if (Capacity() == 0) return;

  using D = std::tuple<Address, Address, uint8_t>;
  std::vector<D> data(NumberOfElements());
  for (int enum_index = 0; enum_index < UsedCapacity(); ++enum_index) {
    int entry = EntryForEnumerationIndex(enum_index);

    data[enum_index] = std::make_tuple(
        KeyAt(entry).ptr(), ValueAtRaw(entry).ptr(), DetailsAt(entry).ToByte());
  }

  Initialize(isolate, meta_table(), Capacity());

  // fixme: use new Handle-less version of Add for this?
  int elements = 0;
  for (D& triple : data) {
    Name name = Name::cast(Object(std::get<0>(triple)));
    Object value = Object::cast(Object(std::get<1>(triple)));
    PropertyDetails details = PropertyDetails::FromByte(std::get<2>(triple));

    uint32_t hash = name.hash();

    int target = FindFirstEmpty(hash);

    SetCtrl(target, swiss_table::H2(hash));
    SetKey(target, name);
    ValueAtPut(target, value);
    DetailsAtPut(target, details);

    int new_enum_index = elements++;
    SetNumberOfElements(elements);
    SetEntryForEnumerationIndex(new_enum_index, target);
  }
}

// The largest value we ever have to store in the enumeration table is
// Capacity() - 1. The largest value we ever have to store for the present or
// deleted element count is MaxUsableCapacity(Capacity()). All data in the
// meta table is unsigned. Using this, we verify the values of the constants
// |kMax1ByteMetaTableCapacity| and |kMax2ByteMetaTableCapacity|.
STATIC_ASSERT(SwissNameDictionary::kMax1ByteMetaTableCapacity - 1 <=
              std::numeric_limits<uint8_t>::max());
STATIC_ASSERT(SwissNameDictionary::MaxUsableCapacity(
                  SwissNameDictionary::kMax1ByteMetaTableCapacity) <=
              std::numeric_limits<uint8_t>::max());
STATIC_ASSERT(SwissNameDictionary::kMax2ByteMetaTableCapacity - 1 <=
              std::numeric_limits<uint16_t>::max());
STATIC_ASSERT(SwissNameDictionary::MaxUsableCapacity(
                  SwissNameDictionary::kMax2ByteMetaTableCapacity) <=
              std::numeric_limits<uint16_t>::max());

template V8_EXPORT_PRIVATE void SwissNameDictionary::Initialize(
    Isolate* isolate, ByteArray meta_table, int capacity);
template V8_EXPORT_PRIVATE void SwissNameDictionary::Initialize(
    LocalIsolate* isolate, ByteArray meta_table, int capacity);

template V8_EXPORT_PRIVATE Handle<SwissNameDictionary>
SwissNameDictionary::Rehash(LocalIsolate* isolate,
                            Handle<SwissNameDictionary> table,
                            int new_capacity);
template V8_EXPORT_PRIVATE Handle<SwissNameDictionary>
SwissNameDictionary::Rehash(Isolate* isolate, Handle<SwissNameDictionary> table,
                            int new_capacity);

}  // namespace internal
}  // namespace v8
