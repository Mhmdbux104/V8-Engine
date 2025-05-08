// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_NUMBER_STRING_CACHE_INL_H_
#define V8_OBJECTS_NUMBER_STRING_CACHE_INL_H_

#include "src/objects/number-string-cache.h"
// Include the non-inl header before the rest of the headers.

#include "src/common/globals.h"
#include "src/handles/handles-inl.h"
#include "src/objects/fixed-array-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8::internal {

// static
template <class IsolateT>
DirectHandle<NumberStringCache> NumberStringCache::New(
    IsolateT* isolate, int capacity, AllocationType allocation) {
  DCHECK_GE(capacity, kInitialNumberStringCacheSize);
  DCHECK_LE(capacity, kMaxCapacity);

  Tagged<NumberStringCache> xs = UncheckedCast<NumberStringCache>(
      isolate->factory()->AllocateRawArray(SizeFor(capacity), allocation));

  ReadOnlyRoots roots{isolate};
  xs->set_map_after_allocation(isolate, roots.number_string_cache_map(),
                               SKIP_WRITE_BARRIER);
  xs->set_capacity(capacity);
#if TAGGED_SIZE_8_BYTES
  xs->optional_padding_ = 0;
#endif
  xs->Clear(roots);

  return handle(xs, isolate);
}

void NumberStringCache::Clear(ReadOnlyRoots roots) {
  for (auto& entry : *this) {
    entry.key_.set_value_as_bits(kHoleNanInt64);
    entry.value_.store_no_write_barrier(roots.empty_string());
  }
}

// static
uint64_t NumberStringCache::EncodeSmiAsBits(Tagged<Smi> key) {
  return (static_cast<uint64_t>(kHoleNanUpper32) << 32) |
         static_cast<uint32_t>(key.value());
}

InternalIndex NumberStringCache::GetEntryIndex(ReadOnlyRoots roots,
                                               uint32_t hash,
                                               bool* out_is_occupied) const {
  InternalIndex entry_index = HashToEntryIndex(hash);
  auto& entry = values()[entry_index.as_uint32()];

  bool is_occupied = entry.value_.load() != roots.empty_string();
  if (out_is_occupied) *out_is_occupied = is_occupied;
  return entry_index;
}

InternalIndex NumberStringCache::FindEntry(ReadOnlyRoots roots,
                                           Tagged<Number> number, uint32_t hash,
                                           bool* out_is_occupied) const {
  InternalIndex entry_index = HashToEntryIndex(hash);
  auto& entry = values()[entry_index.as_uint32()];

  bool is_occupied = entry.value_.load() != roots.empty_string();
  if (out_is_occupied) *out_is_occupied = is_occupied;

  if (is_occupied) {
    if (Is<Smi>(number)) {
      if (entry.key_.value_as_bits() == EncodeSmiAsBits(Cast<Smi>(number))) {
        return entry_index;
      }
    } else {
      if (entry.key_.value_as_bits() ==
          Cast<HeapNumber>(number)->value_as_bits()) {
        return entry_index;
      }
    }
  }
  return InternalIndex::NotFound();
}

InternalIndex NumberStringCache::FindEntry(ReadOnlyRoots roots,
                                           Tagged<Smi> number,
                                           uint32_t hash) const {
  InternalIndex entry_index = HashToEntryIndex(hash);
  auto& entry = values()[entry_index.as_uint32()];

  if (entry.value_.load() != roots.empty_string() &&
      entry.key_.value_as_bits() == EncodeSmiAsBits(number)) {
    return entry_index;
  }
  return InternalIndex::NotFound();
}

InternalIndex NumberStringCache::FindEntry(ReadOnlyRoots roots, double number,
                                           uint32_t hash) const {
  InternalIndex entry_index = HashToEntryIndex(hash);
  auto& entry = values()[entry_index.as_uint32()];

  if (entry.value_.load() != roots.empty_string() &&
      entry.key_.value_as_bits() == base::bit_cast<uint64_t>(number)) {
    return entry_index;
  }
  return InternalIndex::NotFound();
}

NumberStringCache::KeyContents NumberStringCache::GetKey(
    InternalIndex entry_index) const {
  DCHECK(entry_index.is_found());
  auto& entry = values()[entry_index.as_uint32()];

  uint64_t bits = entry.key_.value_as_bits();
  uint32_t upper = static_cast<uint32_t>(bits >> 32);
  if (upper == kHoleNanUpper32) {
    // Smi or empty.
    uint32_t lower = static_cast<uint32_t>(bits);
    return {KeyKind::kSmi,
            {.smi_value = Smi::FromInt(static_cast<int32_t>(lower))}};
  } else {
    return {KeyKind::kDouble, {.double_value = entry.key_.value()}};
  }
}

Tagged<String> NumberStringCache::GetRawValue(InternalIndex entry_index) const {
  DCHECK(entry_index.is_found());
  auto& entry = values()[entry_index.as_uint32()];
  Tagged<String> value = entry.value_.load();
  return value;
}

Tagged<String> NumberStringCache::GetValue(InternalIndex entry_index) const {
  Tagged<String> value = GetRawValue(entry_index);
  DCHECK_NE(value, GetReadOnlyRoots().empty_string());
  return value;
}
void NumberStringCache::Set(Tagged<Number> number, Tagged<String> string,
                            uint32_t hash) {
  InternalIndex entry_index = HashToEntryIndex(hash);
  return Set(entry_index, number, string);
}

void NumberStringCache::Set(InternalIndex entry_index, Tagged<Number> number,
                            Tagged<String> string) {
  DCHECK(entry_index.is_found());
  DCHECK_NE(string, GetReadOnlyRoots().empty_string());

  auto& entry = values()[entry_index.as_uint32()];

  if (Is<Smi>(number)) {
    entry.key_.set_value_as_bits(EncodeSmiAsBits(Cast<Smi>(number)));
  } else {
    entry.key_.set_value_as_bits(Cast<HeapNumber>(number)->value_as_bits());
  }
  entry.value_.store(this, string);
}

void NumberStringCache::Set(Tagged<Smi> number, Tagged<String> string,
                            uint32_t hash) {
  InternalIndex entry_index = HashToEntryIndex(hash);
  return Set(entry_index, number, string);
}

void NumberStringCache::Set(InternalIndex entry_index, Tagged<Smi> number,
                            Tagged<String> string) {
  DCHECK(entry_index.is_found());
  DCHECK_NE(string, GetReadOnlyRoots().empty_string());

  auto& entry = values()[entry_index.as_uint32()];

  entry.key_.set_value_as_bits(EncodeSmiAsBits(number));
  entry.value_.store(this, string);
}

void NumberStringCache::Set(double number, Tagged<String> string,
                            uint32_t hash) {
  InternalIndex entry_index = HashToEntryIndex(hash);
  return Set(entry_index, number, string);
}

void NumberStringCache::Set(InternalIndex entry_index, double number,
                            Tagged<String> string) {
  DCHECK(entry_index.is_found());
  DCHECK_NE(string, GetReadOnlyRoots().empty_string());

  auto& entry = values()[entry_index.as_uint32()];

  entry.key_.set_value_as_bits(base::bit_cast<uint64_t>(number));
  entry.value_.store(this, string);
}

InternalIndex NumberStringCache::HashToEntryIndex(uint32_t hash) const {
  uint32_t mask = capacity_ - 1;
  return InternalIndex(hash & mask);
}

// static
uint32_t NumberStringCache::GetHash(Tagged<Smi> number) {
  return static_cast<uint32_t>(number.value());
}

// static
uint32_t NumberStringCache::GetHash(Tagged<HeapNumber> number) {
  return GetHashImpl(number->value_as_bits());
}

// static
uint32_t NumberStringCache::GetHash(double number) {
  return GetHashImpl(base::bit_cast<uint64_t>(number));
}

// static
uint32_t NumberStringCache::GetHashImpl(uint64_t bits) {
  return static_cast<uint32_t>(bits) ^ static_cast<uint32_t>(bits >> 32);
}

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_NUMBER_STRING_CACHE_INL_H_
