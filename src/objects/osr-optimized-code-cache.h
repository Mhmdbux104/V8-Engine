// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_OSR_OPTIMIZED_CODE_CACHE_H_
#define V8_OBJECTS_OSR_OPTIMIZED_CODE_CACHE_H_

#include "src/objects/fixed-array.h"
// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

class OSROptimizedCodeCache : public WeakFixedArray {
 public:
  DECL_CAST(OSROptimizedCodeCache)

  enum OSRCodeCacheConstants {
    kSharedOffset = 0,
    kCachedCodeOffset = kSharedOffset + 1,
    kOsrIdOffset = kCachedCodeOffset + 1,
    kEntryLength = kOsrIdOffset + 1
  };

  static const int kInitialLength = OSRCodeCacheConstants::kEntryLength * 4;

  static const int kMaxLength = OSRCodeCacheConstants::kEntryLength * 1024;

  // Caches the optimized code |code| corresponding to the shared function
  // |shared| and bailout id |osr_offset| in the OSROptimized code cache.
  // If the OSR code cache wasn't created before it creates a code cache with
  // kOSRCodeCacheInitialLength entries.
  static void AddOptimizedCode(Handle<NativeContext> context,
                               Handle<SharedFunctionInfo> shared,
                               Handle<Code> code, BailoutId osr_offset);
  // Reduces the size of the OSR code cache if the number of valid entries are
  // much lesser than the current capacity of the cache. It uses NeedsTrimming
  // function to decide if the cache size needs to be reduced.
  static void TrimIfNeeded(Handle<NativeContext> context);
  // Sets the OSR optimized code cache to an empty array.
  static void Clear(NativeContext context);

  // Returns the code corresponding to the shared function |shared| and
  // BailoutId |offset| if an entry exists in the cache. Returns an empty
  // object otherwise.
  Code GetOptimizedCode(Handle<SharedFunctionInfo> shared, BailoutId osr_offset,
                        Isolate* isolate);

  // Remove all code objects marked for deoptimization from OSR code cache. This
  // could be called with SealHandleScope, so the code shouldn't create any
  // handles.
  void EvictMarkedCode(Isolate* isolate);

  inline bool is_empty(Isolate* isolate);

 private:
  // Functions that implement heuristics on when to grow / shrink the cache.
  static int GrowCapacity(int curr_capacity);
  static bool NeedsTrimming(int num_valid_entries, int curr_capacity);
  int Compact();

  // Helper functions to get individual items from an entry in the cache.
  Code GetCodeFromEntry(int index);
  SharedFunctionInfo GetSFIFromEntry(int index);
  BailoutId GetBailoutIdFromEntry(int index);

  inline int FindEntry(Handle<SharedFunctionInfo> shared, BailoutId osr_offset);
  inline void ClearEntry(int src, Isolate* isolate);
  inline void InitializeEntry(int entry, SharedFunctionInfo shared, Code code,
                              BailoutId osr_offset);
  inline void CopyEntry(int src, int dst);

  OBJECT_CONSTRUCTORS(OSROptimizedCodeCache, WeakFixedArray);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_OSR_OPTIMIZED_CODE_CACHE_H_
