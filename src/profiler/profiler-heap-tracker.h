// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PROFILER_PROFILER_HEAP_TRACKER_H_
#define V8_PROFILER_PROFILER_HEAP_TRACKER_H_

#include <memory>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/base/platform/mutex.h"

namespace v8 {
namespace internal {

using FreeRegionList = std::vector<std::pair<size_t, size_t>>;

class ProfilerHeapObserver {
 public:
  virtual void OnRegionsFreed(
      std::shared_ptr<FreeRegionList const> regions) = 0;
};

// Tracks freed regions of the heap for use in garbage collection on a profiler
// background thread.
class ProfilerHeapTracker {
 public:
  // Purges the given (freed) regions of memory of all code map metadata.
  void ClearRegions(std::shared_ptr<FreeRegionList const> regions);

  void AddObserver(ProfilerHeapObserver* observer);
  void RemoveObserver(ProfilerHeapObserver* observer);
  bool HasObservers();

 private:
  std::unordered_set<ProfilerHeapObserver*> observers_;
  base::Mutex observers_mutex_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_PROFILER_PROFILER_HEAP_TRACKER_H_
