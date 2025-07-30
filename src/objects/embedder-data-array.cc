// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/embedder-data-array.h"

#include "src/execution/isolate.h"
#include "src/objects/embedder-data-array-inl.h"

namespace v8 {
namespace internal {

#ifdef V8_ENABLE_SANDBOX
namespace {
ExternalPointerHandle LoadExternalPointerHandle(const EmbedderDataSlot& slot) {
  Address loc = slot.address() + EmbedderDataSlot::kExternalPointerOffset;
  return ExternalPointerSlot(loc, kAnyExternalPointerTagRange)
      .Relaxed_LoadHandle();
}
}  // namespace
#endif

// static
DirectHandle<EmbedderDataArray> EmbedderDataArray::EnsureCapacity(
    Isolate* isolate, DirectHandle<EmbedderDataArray> array, int index) {
  if (index < array->length()) return array;
  DCHECK_LT(index, kMaxLength);
  DirectHandle<EmbedderDataArray> new_array =
      isolate->factory()->NewEmbedderDataArray(index + 1);
  DisallowGarbageCollection no_gc;
  for (int i = 0; i < array->length(); i++) {
    EmbedderDataSlot src(*array, i);
    EmbedderDataSlot dest(*new_array, i);
#ifdef V8_ENABLE_SANDBOX
    ExternalPointerHandle src_handle = LoadExternalPointerHandle(src);
    if (src_handle != kNullExternalPointerHandle) {
      dest.store_raw({isolate}, src.load_raw({isolate}, no_gc), no_gc);
      src.store_raw({isolate}, 0, no_gc);
    } else {
      EmbedderDataSlot::store_tagged(*new_array, i, src.load_tagged());
    }
#else
    // Check if the LSB is 0, in which case it is either a Smi or an aligned
    // pointer. In both cases, no write barrier is needed.
    EmbedderDataSlot::RawData src_data = src.load_raw({isolate}, no_gc);
    if ((src_data & 0x1) == 0) {
      dest.store_raw({isolate}, src.load_raw({isolate}, no_gc), no_gc);
    } else {
      EmbedderDataSlot::store_tagged(*new_array, i, src.load_tagged());
    }
#endif  // V8_ENABLE_SANDBOX
  }
  return new_array;
}

}  // namespace internal
}  // namespace v8
