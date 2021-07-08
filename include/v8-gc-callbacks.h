// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_GC_CALLBACKS_H_
#define INCLUDE_V8_GC_CALLBACKS_H_

namespace v8 {

/**
 * Applications can register callback functions which will be called before and
 * after certain garbage collection operations.  Allocations are not allowed in
 * the callback functions, you therefore cannot manipulate objects (set or
 * delete properties for example) since it is possible such operations will
 * result in the allocation of objects.
 */
enum GCType {
  kGCTypeScavenge = 1 << 0,
  kGCTypeMarkSweepCompact = 1 << 1,
  kGCTypeIncrementalMarking = 1 << 2,
  kGCTypeProcessWeakCallbacks = 1 << 3,
  kGCTypeAll = kGCTypeScavenge | kGCTypeMarkSweepCompact |
               kGCTypeIncrementalMarking | kGCTypeProcessWeakCallbacks
};

/**
 * `GCCallbackFlags` is used to signal additional information about the GC
 * callback.
 *   - `kGCCallbackFlagConstructRetainedObjectInfos`: The GC callback is for
 *     constructing retained object infos.
 *   - `kGCCallbackFlagForced`: The GC callback is for a forced GC for testing.
 *   - `kGCCallbackFlagSynchronousPhantomCallbackProcessing`: The GC callback
 *     is called synchronously without getting posted to an idle task.
 *   - `kGCCallbackFlagCollectAllAvailableGarbage`: The GC callback is called
 *     in a phase where V8 is trying to collect all available garbage
 *     (e.g., handling a low memory notification).
 *   - `kGCCallbackScheduleIdleGarbageCollection`: The GC callback is called to
 *     trigger an idle garbage collection.
 */
enum GCCallbackFlags {
  kNoGCCallbackFlags = 0,
  kGCCallbackFlagConstructRetainedObjectInfos = 1 << 1,
  kGCCallbackFlagForced = 1 << 2,
  kGCCallbackFlagSynchronousPhantomCallbackProcessing = 1 << 3,
  kGCCallbackFlagCollectAllAvailableGarbage = 1 << 4,
  kGCCallbackFlagCollectAllExternalMemory = 1 << 5,
  kGCCallbackScheduleIdleGarbageCollection = 1 << 6,
};

/**
 * Callback used to intercept garbage collections.
 */
using GCCallback = void (*)(GCType type, GCCallbackFlags flags);

}  // namespace v8

#endif  // INCLUDE_V8_GC_CALLBACKS_H_
