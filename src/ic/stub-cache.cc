// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/ic/stub-cache.h"

#include "src/ast/ast.h"
#include "src/base/bits.h"
#include "src/heap/heap-inl.h"  // For InYoungGeneration().
#include "src/ic/ic-inl.h"
#include "src/logging/counters.h"

#ifdef V8_COMPRESS_POINTERS
#include "src/common/ptr-compr-inl.h"
#endif

namespace v8 {
namespace internal {

inline bool EntryCheckFieldEqual(Address always_decompressed,
                                 Tagged_t maybe_compressed) {
#ifdef V8_COMPRESS_POINTERS
  return DecompressTaggedPointer(always_decompressed, maybe_compressed) ==
         always_decompressed;
#else
  return maybe_compressed == always_decompressed;
#endif
}

Name StubCache::ReadEntryName(StubCache::Entry* selected_entry) {
#ifdef V8_COMPRESS_POINTERS
  DEFINE_ROOT_VALUE(isolate());
  return Name::cast(
      Object(DecompressTaggedPointer(ROOT_VALUE, selected_entry->key)));
#else
  return Name::cast(Object(selected_entry->key));
#endif
}

MaybeObject StubCache::ReadEntryHandler(StubCache::Entry* selected_entry) {
#ifdef V8_COMPRESS_POINTERS
  DEFINE_ROOT_VALUE(isolate());
  return MaybeObject(
      DecompressTaggedPointer(ROOT_VALUE, selected_entry->value));
#else
  return MaybeObject(selected_entry->value);
#endif
}

Map StubCache::ReadEntryMap(StubCache::Entry* selected_entry) {
#ifdef V8_COMPRESS_POINTERS
  DEFINE_ROOT_VALUE(isolate());
  return Map::cast(
      Object(DecompressTaggedPointer(ROOT_VALUE, selected_entry->map)));
#else
  return Map::cast(Object(selected_entry->map));
#endif
}

void StubCache::WriteEntry(StubCache::Entry* selected_entry, Name name, Map map,
                           MaybeObject handler) {
#ifdef V8_COMPRESS_POINTERS
  selected_entry->key = CompressTagged(name.ptr());
  selected_entry->map = CompressTagged(map.ptr());
  selected_entry->value = CompressTagged(handler.ptr());
#else
  selected_entry->key = name.ptr();
  selected_entry->map = map.ptr();
  selected_entry->value = handler.ptr();
#endif
}

StubCache::StubCache(Isolate* isolate) : isolate_(isolate) {
  // Ensure the nullptr (aka Smi::kZero) which StubCache::Get() returns
  // when the entry is not found is not considered as a handler.
  DCHECK(!IC::IsHandler(MaybeObject()));
}

void StubCache::Initialize() {
  DCHECK(base::bits::IsPowerOfTwo(kPrimaryTableSize));
  DCHECK(base::bits::IsPowerOfTwo(kSecondaryTableSize));
  Clear();
}

// Hash algorithm for the primary table.  This algorithm is replicated in
// assembler for every architecture.  Returns an index into the table that
// is scaled by 1 << kCacheIndexShift.
int StubCache::PrimaryOffset(Name name, Map map) {
  STATIC_ASSERT(kCacheIndexShift == Name::kHashShift);
  // Compute the hash of the name (use entire hash field).
  DCHECK(name.HasHashCode());
  uint32_t field = name.hash_field();
  // Using only the low bits in 64-bit mode is unlikely to increase the
  // risk of collision even if the heap is spread over an area larger than
  // 4Gb (and not at all if it isn't).
  uint32_t map_low32bits =
      static_cast<uint32_t>(map.ptr() ^ (map.ptr() >> kMapKeyShift));
  // Base the offset on a simple combination of name and map.
  uint32_t key = map_low32bits + field;
  return key & ((kPrimaryTableSize - 1) << kCacheIndexShift);
}

// Hash algorithm for the secondary table.  This algorithm is replicated in
// assembler for every architecture.  Returns an index into the table that
// is scaled by 1 << kCacheIndexShift.
int StubCache::SecondaryOffset(Name name, int seed) {
  // Use the seed from the primary cache in the secondary cache.
  uint32_t name_low32bits = static_cast<uint32_t>(name.ptr());
  uint32_t key = (seed - name_low32bits) + kSecondaryMagic;
  return key & ((kSecondaryTableSize - 1) << kCacheIndexShift);
}

int StubCache::PrimaryOffsetForTesting(Name name, Map map) {
  return PrimaryOffset(name, map);
}

int StubCache::SecondaryOffsetForTesting(Name name, int seed) {
  return SecondaryOffset(name, seed);
}

#ifdef DEBUG
namespace {

bool CommonStubCacheChecks(StubCache* stub_cache, Name name, Map map,
                           MaybeObject handler) {
  // Validate that the name and handler do not move on scavenge, and that we
  // can use identity checks instead of structural equality checks.
  DCHECK(!Heap::InYoungGeneration(name));
  DCHECK(!Heap::InYoungGeneration(handler));
  DCHECK(name.IsUniqueName());
  DCHECK(name.HasHashCode());
  if (handler->ptr() != kNullAddress) DCHECK(IC::IsHandler(handler));
  return true;
}

}  // namespace
#endif

void StubCache::Set(Name name, Map map, MaybeObject handler) {
  DCHECK(CommonStubCacheChecks(this, name, map, handler));

  // Compute the primary entry.
  int primary_offset = PrimaryOffset(name, map);
  Entry* primary = entry(primary_, primary_offset);
  MaybeObject old_handler = ReadEntryHandler(primary);
  Map undefined_map = ReadOnlyRoots(isolate()).undefined_map();

  // If the primary entry has useful data in it, we retire it to the
  // secondary cache before overwriting it.
  if (old_handler != MaybeObject::FromObject(
                         isolate()->builtins()->builtin(Builtins::kIllegal)) &&
      !EntryCheckFieldEqual(undefined_map.ptr(), primary->map)) {
    Map old_map = ReadEntryMap(primary);
    int seed = PrimaryOffset(ReadEntryName(primary), old_map);
    int secondary_offset = SecondaryOffset(ReadEntryName(primary), seed);
    Entry* secondary = entry(secondary_, secondary_offset);
    *secondary = *primary;
  }

  // Update primary cache.
  WriteEntry(primary, name, map, handler);

  isolate()->counters()->megamorphic_stub_cache_updates()->Increment();
}

MaybeObject StubCache::Get(Name name, Map map) {
  DCHECK(CommonStubCacheChecks(this, name, map, MaybeObject()));
  int primary_offset = PrimaryOffset(name, map);
  Entry* primary = entry(primary_, primary_offset);
  if (EntryCheckFieldEqual(name.ptr(), primary->key) &&
      EntryCheckFieldEqual(map.ptr(), primary->map)) {
    return ReadEntryHandler(primary);
  }
  int secondary_offset = SecondaryOffset(name, primary_offset);
  Entry* secondary = entry(secondary_, secondary_offset);
  if (EntryCheckFieldEqual(name.ptr(), secondary->key) &&
      EntryCheckFieldEqual(map.ptr(), secondary->map)) {
    return ReadEntryHandler(secondary);
  }
  return MaybeObject();
}

void StubCache::Clear() {
  MaybeObject empty = MaybeObject::FromObject(
      isolate_->builtins()->builtin(Builtins::kIllegal));
  Name empty_string = ReadOnlyRoots(isolate()).empty_string();
  Map undefined_map = ReadOnlyRoots(isolate()).undefined_map();
  for (int i = 0; i < kPrimaryTableSize; i++) {
    WriteEntry(&primary_[i], empty_string, undefined_map, empty);
  }
  for (int j = 0; j < kSecondaryTableSize; j++) {
    WriteEntry(&secondary_[j], empty_string, undefined_map, empty);
  }
}

}  // namespace internal
}  // namespace v8
