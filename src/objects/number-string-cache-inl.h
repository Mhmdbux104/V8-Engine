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

uint32_t SmiStringCache::capacity() const {
  return (Super::capacity() - kFirstEntryIndex) / kEntrySize;
}

InternalIndex SmiStringCache::GetEntryFor(Tagged<Smi> number) const {
  uint32_t hash = static_cast<uint32_t>(number.value());
  uint32_t mask = capacity() - 1;
  return InternalIndex{hash & mask};
}

// static
InternalIndex SmiStringCache::GetEntryFor(Isolate* isolate,
                                          Tagged<Smi> number) {
  return isolate->factory()->smi_string_cache()->GetEntryFor(number);
}

// static
Handle<Object> SmiStringCache::Get(Isolate* isolate, InternalIndex entry,
                                   Tagged<Smi> number) {
  DisallowGarbageCollection no_gc;
  Factory* factory = isolate->factory();
  Tagged<SmiStringCache> cache = *factory->smi_string_cache();
  uint32_t entry_index = entry.as_uint32() * kEntrySize + kFirstEntryIndex;

  Tagged<Object> key = cache->get(entry_index + kEntryKeyIndex);
  const bool match = (key == number);

  if (V8_UNLIKELY(v8_flags.native_code_counters)) {
    Counters* counters = isolate->counters();
    counters->number_string_cache_smi_probes()->Increment();
    if (!match) {
      counters->number_string_cache_smi_misses()->Increment();
    }
  }

  if (match) {
    auto string = Cast<String>(cache->get(entry_index + kEntryValueIndex));
    return handle(string, isolate);
  }
  return factory->undefined_value();
}

// static
void SmiStringCache::Set(Isolate* isolate, InternalIndex entry,
                         Tagged<Smi> number, DirectHandle<String> string) {
  // Smi::zero() must never be put into this cache, one must read the value
  // from preallocated_number_string_table instead.
  DCHECK_NE(number, kEmptySentinel);

  // if (!isolate->CanUseSmiStringCache()) {
  //   return;
  // }

  DirectHandle<SmiStringCache> cache = isolate->factory()->smi_string_cache();

  // if (isolate->CheckSmiStringCacheMissCountThreshold()) {
  //   // Too many consecutive misses, cache doesn't seem to be usable.
  //   // Disable it for next GCs.
  //   if (v8_flags.trace_number_string_cache) {
  //     PrintF(
  //         "=== SmiStringCache is not helpful, disable until next GCs, "
  //         "current utilization: %d / %d\n",
  //         cache->GetUsedEntriesCount(), cache->capacity());
  //   }
  //   CHECK_LT(0u, v8_flags.skip_smi_string_cache_for_gc_cycles);
  //   isolate->DisableSmiStringCacheForNextGCCycles();
  //   // cache->Clear();
  //   return;
  // }

  DCHECK_EQ(entry, cache->GetEntryFor(number));
  uint32_t entry_index = entry.as_uint32() * kEntrySize + kFirstEntryIndex;

  // Switch to full-size mode if the entry is already occupied.
  if (cache->get(entry_index + kEntryKeyIndex) != kEmptySentinel &&
      (cache->capacity() == kInitialSize) &&
      !isolate->MemorySaverModeEnabled()) {
    if (v8_flags.trace_number_string_cache) {
      PrintF("=== SmiStringCache grow, current utilization: %d / %d\n",
             cache->GetUsedEntriesCount(), cache->capacity());
    }
    // Allocate full-size cache, recompute the entry and proceed with adding
    // the entry.
    uint32_t full_size = 1 << v8_flags.smi_string_cache_size_log2;
    CHECK_LT(kInitialSize, full_size);
    CHECK_LE(full_size, kMaxCapacity);
    cache = SmiStringCache::New(isolate, full_size, AllocationType::kOld);
    isolate->heap()->SetSmiStringCache(*cache);

    entry = cache->GetEntryFor(number);
    entry_index = entry.as_uint32() * kEntrySize + kFirstEntryIndex;
  }
  DisallowGarbageCollection no_gc;
  cache->set(entry_index + kEntryKeyIndex, number);
  cache->set(entry_index + kEntryValueIndex, *string);
}

// static
template <class IsolateT>
DirectHandle<SmiStringCache> SmiStringCache::New(IsolateT* isolate,
                                                 int capacity,
                                                 AllocationType allocation) {
  std::optional<DisallowGarbageCollection> no_gc;
  DirectHandle<SmiStringCache> result = Cast<SmiStringCache>(Allocate(
      isolate, capacity * kEntrySize + kFirstEntryIndex, &no_gc, allocation));
  result->Clear();
  return result;
}

void SmiStringCache::Clear() {
  MemsetTagged(RawFieldOfFirstElement(), kEmptySentinel, Super::capacity());
}

// Returns entry index corresponding to given number.
InternalIndex DoubleStringCache::GetEntryFor(Tagged<HeapNumber> number) const {
  uint64_t bits = number->value_as_bits();
  uint32_t hash =
      static_cast<uint32_t>(bits) ^ static_cast<uint32_t>(bits >> 32);
  uint32_t mask = capacity() - 1;
  return InternalIndex{hash & mask};
}

// static
InternalIndex DoubleStringCache::GetEntryFor(Isolate* isolate,
                                             Tagged<HeapNumber> number) {
  return isolate->factory()->double_string_cache()->GetEntryFor(number);
}

// static
Handle<Object> DoubleStringCache::Get(Isolate* isolate, InternalIndex entry,
                                      Tagged<HeapNumber> number) {
  DisallowGarbageCollection no_gc;
  Factory* factory = isolate->factory();

  if (!isolate->CanUseDoubleStringCache()) {
    return factory->undefined_value();
  }

  Tagged<DoubleStringCache> cache = *factory->double_string_cache();
  uint32_t entry_index = entry.as_uint32() * kEntrySize + kFirstEntryIndex;

  Tagged<Object> key = cache->get(entry_index + kEntryKeyIndex);
  const bool match = (key == number ||
                      (!IsSmi(key) && Cast<HeapNumber>(key)->value_as_bits() ==
                                          number->value_as_bits()));

  if (V8_UNLIKELY(v8_flags.native_code_counters)) {
    Counters* counters = isolate->counters();
    counters->number_string_cache_double_probes()->Increment();
    if (!match) {
      counters->number_string_cache_double_misses()->Increment();
    }
  }

  if (match) {
    isolate->ResetDoubleStringCacheMissCount();
    auto string = Cast<String>(cache->get(entry_index + kEntryValueIndex));
    return handle(string, isolate);
  }
  return factory->undefined_value();
}

// static
void DoubleStringCache::Set(Isolate* isolate, InternalIndex entry,
                            DirectHandle<HeapNumber> number,
                            DirectHandle<String> string) {
  // Smi::zero() must never be put into this cache, one must read the value
  // from preallocated_number_string_table instead.
  DCHECK_NE(*number, kEmptySentinel);

  if (!isolate->CanUseDoubleStringCache()) {
    return;
  }

  DirectHandle<DoubleStringCache> cache =
      isolate->factory()->double_string_cache();

  if (isolate->CheckDoubleStringCacheMissCountThreshold()) {
    // Too many consecutive misses, cache doesn't seem to be usable.
    // Disable it for next GCs.
    if (v8_flags.trace_number_string_cache) {
      PrintF(
          "=== DoubleStringCache is not helpful, disable until next GCs, "
          "current utilization: %d / %d\n",
          cache->GetUsedEntriesCount(), cache->capacity());
    }
    CHECK_LT(0u, v8_flags.skip_double_string_cache_for_gc_cycles);
    isolate->DisableDoubleStringCacheForNextGCCycles();
    // cache->Clear();
    return;
  }

  DCHECK_EQ(entry, cache->GetEntryFor(*number));
  uint32_t entry_index = entry.as_uint32() * kEntrySize + kFirstEntryIndex;

  const bool is_empty_entry =
      cache->get(entry_index + kEntryKeyIndex) == kEmptySentinel;

  if (!is_empty_entry && (cache->capacity() == kInitialSize) &&
      !isolate->MemorySaverModeEnabled()) {
    // Switch to full-size mode if the entry is already occupied.
    DCHECK(!is_empty_entry);
    if (v8_flags.trace_number_string_cache) {
      PrintF("=== DoubleStringCache grow, current utilization: %d / %d\n",
             cache->GetUsedEntriesCount(), cache->capacity());
    }
    // Allocate full-size cache, recompute the entry and proceed with adding
    // the entry.
    uint32_t full_size = 1 << v8_flags.double_string_cache_size_log2;
    CHECK_LT(kInitialSize, full_size);
    CHECK_LE(full_size, kMaxCapacity);
    cache = DoubleStringCache::New(isolate, full_size, AllocationType::kOld);
    isolate->heap()->SetDoubleStringCache(*cache);

    entry = cache->GetEntryFor(*number);
    entry_index = entry.as_uint32() * kEntrySize + kFirstEntryIndex;
  }
  DisallowGarbageCollection no_gc;
  cache->set(entry_index + kEntryKeyIndex, *number);
  cache->set(entry_index + kEntryValueIndex, *string);
}

// static
template <class IsolateT>
DirectHandle<DoubleStringCache> DoubleStringCache::New(
    IsolateT* isolate, int capacity, AllocationType allocation) {
  DirectHandle<SmiStringCache> result =
      SmiStringCache::New(isolate, capacity, allocation);
  return Cast<DoubleStringCache>(result);
}

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_NUMBER_STRING_CACHE_INL_H_
