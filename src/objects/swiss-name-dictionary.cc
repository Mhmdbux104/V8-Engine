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
  DCHECK(entry.is_found());
  DCHECK_LT(entry.as_int(), table->Capacity());
  DCHECK(IsFull(table->GetCtrl(entry.as_int())));

  int i = entry.as_int();

  Object hole = ReadOnlyRoots(isolate).the_hole_value();

  table->SetCtrl(i, Ctrl::kDeleted);
  table->SetKey(i, hole);
  table->SetValue(i, hole);
  // We leave the PropertyDetails unchanged because they are not relevant for
  // GC.

  int nof = table->NumberOfElements();
  table->SetNumberOfElements(nof - 1);
  int nod = table->NumberOfDeletedElements();
  table->SetNumberOfDeletedElements(nod + 1);

  // FIXME: abseil does not shrink on deletion, but OrderedNameDictioanry does.
  // Abseil may remove deleted elements on insertion, though
  return table;
  // return Shrink(isolate, table);
}

// static
template <typename LocalIsolate>
Handle<SwissNameDictionary> SwissNameDictionary::Rehash(
    LocalIsolate* isolate, Handle<SwissNameDictionary> table,
    int new_capacity) {
  // FIXME: No support for in-place rehashing yet. See Abseils
  // rehash_and_grow_if_necessary

  DCHECK(IsValidCapacity(new_capacity));
  ReadOnlyRoots roots(isolate);

  Handle<SwissNameDictionary> new_table =
      isolate->factory()->NewSwissNameDictionaryWithCapacity(
          new_capacity, AllocationType::kYoung);

  DisallowHeapAllocation no_gc;

  for (int enum_index = 0; enum_index < table->UsedCapacity(); ++enum_index) {
    int entry = table->EntryForEnumerationIndex(enum_index);

    Object key;

    if (table->ToKey(roots, entry, &key)) {
      Object value = table->ValueAtRaw(entry);
      PropertyDetails details = table->DetailsAt(entry);

      // FIXME: inline necessary parts of Add here? for example, no need to set
      // number of elements n times
      new_table = SwissNameDictionary::Add(isolate, new_table,
                                           handle(Name::cast(key), isolate),
                                           handle(value, isolate), details);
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

  Handle<SwissNameDictionary> copy =
      isolate->factory()->NewSwissNameDictionaryWithCapacity(
          table->Capacity(), AllocationType::kYoung);
  ByteArray original_meta_table = table->meta_table();
  ByteArray copy_meta_table = copy->meta_table();

  void* original_start =
      reinterpret_cast<void*>(table->field_address(PrefixOffset()));
  void* copy_start =
      reinterpret_cast<void*>(copy->field_address(PrefixOffset()));
  size_t size = SizeFor(table->Capacity());
  MemCopy(copy_start, original_start, size);

  copy->set_meta_table(copy_meta_table);
  copy_meta_table.copy_in(0, original_meta_table.GetDataStartAddress(),
                          original_meta_table.length());

  return copy;
}

// static
Handle<SwissNameDictionary> SwissNameDictionary::Shrink(
    Isolate* isolate, Handle<SwissNameDictionary> table) {
  // FIXME: right algorithm for deciding when to shrink? This is the one from
  // ordered hash table, not abseil.
  int nof = table->NumberOfElements();
  int capacity = table->Capacity();
  if (nof >= (capacity >> 2)) return table;
  return Rehash(isolate, table, capacity / 2);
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
