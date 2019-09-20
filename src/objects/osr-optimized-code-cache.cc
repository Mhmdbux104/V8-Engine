// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/isolate-inl.h"
#include "src/objects/code.h"
#include "src/objects/maybe-object.h"
#include "src/objects/shared-function-info.h"

#include "src/objects/osr-optimized-code-cache.h"

namespace v8 {
namespace internal {

void OSROptimizedCodeCache::AddOptimizedCode(
    Handle<NativeContext> native_context, Handle<SharedFunctionInfo> shared,
    Handle<Code> code, BailoutId osr_offset) {
  DCHECK(!osr_offset.IsNone());
  DCHECK(code->kind() == Code::OPTIMIZED_FUNCTION);
  STATIC_ASSERT(kEntryLength == 3);
  Isolate* isolate = native_context->GetIsolate();
  if (isolate->serializer_enabled()) return;

  Handle<OSROptimizedCodeCache> osr_cache(
      native_context->GetOSROptimizedCodeCache(), isolate);
  if (osr_cache->is_empty(isolate)) {
    // Create a new OSR cache
    osr_cache = Handle<OSROptimizedCodeCache>::cast(
        isolate->factory()->NewWeakFixedArray(kInitialLength,
                                              AllocationType::kOld));
    for (int i = 0; i < kInitialLength; i++) {
      osr_cache->Set(i, HeapObjectReference::ClearedValue(isolate));
    }
    native_context->set_osr_code_cache(*osr_cache);
    osr_cache->InitializeEntry(0, *shared, *code, osr_offset);
    return;
  }

  int entry = osr_cache->FindEntry(shared, osr_offset);
  if (entry >= 0) {
    // There is an existing entry, Just update the code of the entry to avoid
    // duplicates.
    osr_cache->Set(entry + OSRCodeCacheConstants::kCachedCodeOffset,
                   HeapObjectReference::Weak(*code));
    return;
  }

  DCHECK_EQ(entry, -1);
  for (int index = 0; index < osr_cache->length(); index += kEntryLength) {
    if (osr_cache->Get(index + kSharedOffset)->IsCleared() ||
        osr_cache->Get(index + kCachedCodeOffset)->IsCleared()) {
      entry = index;
      break;
    }
  }

  if (entry == -1 && osr_cache->length() < kMaxLength) {
    entry = osr_cache->length();
    // Grow the OSR cache
    int old_length = osr_cache->length();
    int grow_by = GrowCapacity(osr_cache->length()) - osr_cache->length();
    DCHECK_GT(grow_by, kEntryLength);
    osr_cache = Handle<OSROptimizedCodeCache>::cast(
        isolate->factory()->CopyWeakFixedArrayAndGrow(osr_cache, grow_by));
    for (int i = old_length; i < osr_cache->length(); i++) {
      osr_cache->Set(i, HeapObjectReference::ClearedValue(isolate));
    }
    native_context->set_osr_code_cache(*osr_cache);
  } else if (entry == -1) {
    // We reached max capacity cannot grow further. Reuse an existing entry.
    // TODO(mythria): We could use better mechanisms (like lru) to replace
    // existing entries. Though we don't expect this to be a common case, so
    // for now choosing to replace the first entry.
    entry = 0;
  }

  osr_cache->InitializeEntry(entry, *shared, *code, osr_offset);
}

void OSROptimizedCodeCache::Clear(NativeContext native_context) {
  native_context.set_osr_code_cache(
      *native_context.GetIsolate()->factory()->empty_weak_fixed_array());
}

void OSROptimizedCodeCache::TrimIfNeeded(Handle<NativeContext> native_context) {
  Handle<OSROptimizedCodeCache> osr_cache(
      native_context->GetOSROptimizedCodeCache(), native_context->GetIsolate());
  Isolate* isolate = native_context->GetIsolate();
  int capacity_for_valid_entries = osr_cache->Compact() * kEntryLength;
  if (NeedsTrimming(capacity_for_valid_entries, osr_cache->length())) {
    Handle<OSROptimizedCodeCache> new_osr_cache =
        Handle<OSROptimizedCodeCache>::cast(
            isolate->factory()->NewWeakFixedArray(
                GrowCapacity(capacity_for_valid_entries),
                AllocationType::kOld));
    {
      DisallowHeapAllocation no_gc;
      new_osr_cache->CopyElements(native_context->GetIsolate(), 0, *osr_cache,
                                  0, new_osr_cache->length(),
                                  new_osr_cache->GetWriteBarrierMode(no_gc));
    }
    native_context->set_osr_code_cache(*new_osr_cache);
  }
}

Code OSROptimizedCodeCache::GetOptimizedCode(Handle<SharedFunctionInfo> shared,
                                             BailoutId osr_offset,
                                             Isolate* isolate) {
  DisallowHeapAllocation no_gc;
  int index = FindEntry(shared, osr_offset);
  if (index == -1) return Code();
  Code code = GetCodeFromEntry(index);
  if (code.is_null()) {
    ClearEntry(index, isolate);
    return code;
  }
  DCHECK(code.is_optimized_code() && !code.marked_for_deoptimization());
  return code;
}

void OSROptimizedCodeCache::EvictMarkedCode(Isolate* isolate) {
  // This can be called from SealHandleScope while processing interrupts.
  DisallowHeapAllocation no_gc;
  if (is_empty(isolate)) return;
  for (int index = 0; index < length(); index += kEntryLength) {
    MaybeObject code_entry = Get(index + kCachedCodeOffset);
    HeapObject heap_object;
    if (!code_entry->GetHeapObject(&heap_object)) continue;

    DCHECK(heap_object.IsCode());
    DCHECK(Code::cast(heap_object).is_optimized_code());
    if (!Code::cast(heap_object).marked_for_deoptimization()) continue;

    ClearEntry(index, isolate);
  }
}

int OSROptimizedCodeCache::Compact() {
  // Re-adjust the cache so all the valid entries are one side. This would
  // help to reduce the capacity of the cache if needed.
  int prev_valid_index = -1;
  for (int curr_index = 0; curr_index < length(); curr_index += kEntryLength) {
    if (Get(curr_index + kSharedOffset)->IsCleared() ||
        Get(curr_index + kCachedCodeOffset)->IsCleared()) {
      continue;
    }
    if (prev_valid_index + 1 != curr_index) {
      CopyEntry(curr_index, prev_valid_index + 1);
    }
    prev_valid_index += kEntryLength;
  }
  return prev_valid_index + 1;
}

Code OSROptimizedCodeCache::GetCodeFromEntry(int index) {
  DCHECK_LE(index + OSRCodeCacheConstants::kEntryLength, length());
  HeapObject code_entry;
  Get(index + OSRCodeCacheConstants::kCachedCodeOffset)
      ->GetHeapObject(&code_entry);
  return code_entry.is_null() ? Code() : Code::cast(code_entry);
}

SharedFunctionInfo OSROptimizedCodeCache::GetSFIFromEntry(int index) {
  DCHECK_LE(index + OSRCodeCacheConstants::kEntryLength, length());
  HeapObject sfi_entry;
  Get(index + OSRCodeCacheConstants::kSharedOffset)->GetHeapObject(&sfi_entry);
  return sfi_entry.is_null() ? SharedFunctionInfo()
                             : SharedFunctionInfo::cast(sfi_entry);
}

BailoutId OSROptimizedCodeCache::GetBailoutIdFromEntry(int index) {
  DCHECK_LE(index + OSRCodeCacheConstants::kEntryLength, length());
  Smi osr_offset_entry;
  Get(index + kOsrIdOffset)->ToSmi(&osr_offset_entry);
  return BailoutId(osr_offset_entry.value());
}

int OSROptimizedCodeCache::FindEntry(Handle<SharedFunctionInfo> shared,
                                     BailoutId osr_offset) {
  DisallowHeapAllocation no_gc;
  DCHECK(!osr_offset.IsNone());
  for (int index = 0; index < length(); index += kEntryLength) {
    if (GetSFIFromEntry(index) != *shared) continue;
    if (GetBailoutIdFromEntry(index) != osr_offset) continue;
    return index;
  }
  return -1;
}

void OSROptimizedCodeCache::ClearEntry(int index, Isolate* isolate) {
  // Clear the entry
  Set(index + OSRCodeCacheConstants::kSharedOffset,
      HeapObjectReference::ClearedValue(isolate));
  Set(index + OSRCodeCacheConstants::kCachedCodeOffset,
      HeapObjectReference::ClearedValue(isolate));
  Set(index + OSRCodeCacheConstants::kOsrIdOffset,
      HeapObjectReference::ClearedValue(isolate));
}

void OSROptimizedCodeCache::InitializeEntry(int entry,
                                            SharedFunctionInfo shared,
                                            Code code, BailoutId osr_offset) {
  Set(entry + OSRCodeCacheConstants::kSharedOffset,
      HeapObjectReference::Weak(shared));
  Set(entry + OSRCodeCacheConstants::kCachedCodeOffset,
      HeapObjectReference::Weak(code));
  Set(entry + OSRCodeCacheConstants::kOsrIdOffset,
      MaybeObject::FromSmi(Smi::FromInt(osr_offset.ToInt())));
}

void OSROptimizedCodeCache::CopyEntry(int src, int dst) {
  Set(dst + OSRCodeCacheConstants::kSharedOffset,
      Get(src + OSRCodeCacheConstants::kSharedOffset));
  Set(dst + OSRCodeCacheConstants::kCachedCodeOffset,
      Get(src + OSRCodeCacheConstants::kCachedCodeOffset));
  Set(dst + OSRCodeCacheConstants::kOsrIdOffset, Get(src + kOsrIdOffset));
}

int OSROptimizedCodeCache::GrowCapacity(int curr_length) {
  // TODO(mythria): This is a randomly chosen heuristic and is not based on any
  // data. We may have to tune this later.
  return curr_length == 0 ? kInitialLength : curr_length * 2;
}

bool OSROptimizedCodeCache::NeedsTrimming(int num_valid_entries,
                                          int curr_length) {
  return curr_length > num_valid_entries * 3;
}

}  // namespace internal
}  // namespace v8
