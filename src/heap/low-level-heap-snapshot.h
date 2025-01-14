// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_LOW_LEVEL_HEAP_SNAPSHOT_H_
#define V8_HEAP_LOW_LEVEL_HEAP_SNAPSHOT_H_

namespace v8::internal {
class Heap;
class SafepointScope;

void GenerateLowLevelHeapSnapshot(Heap* heap,
                                  const SafepointScope& safepoint_scope, bool all_types, int cache_size);
}  // namespace v8::internal

#endif  // V8_HEAP_LOW_LEVEL_HEAP_SNAPSHOT_H_
