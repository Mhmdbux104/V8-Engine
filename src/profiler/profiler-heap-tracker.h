// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PROFILER_PROFILER_HEAP_TRACKER_H_
#define V8_PROFILER_PROFILER_HEAP_TRACKER_H_

#include <memory>
#include <utility>
#include <unordered_set>
#include <vector>

namespace v8 {
namespace internal {

class Isolate;
class ProfilerCodeObserver;

// Tracks freed regions of the heap for use in garbage collection on a profiler
// background thread.
class ProfilerHeapTracker {
 public:
  using RegionList = std::vector<std::pair<size_t, size_t>>;

  // Purges the given (freed) regions of memory of all code map metadata.
  void ClearRegions(std::shared_ptr<RegionList const> regions);

  // TODO(acomminos): gate behind a more precise interface
  void add_observer(ProfilerCodeObserver* observer) { observers_.insert(observer); }
  void remove_observer(ProfilerCodeObserver* observer) { observers_.erase(observer); }

 private:
  std::unordered_set<ProfilerCodeObserver*> observers_;
  std::shared_ptr<std::vector<std::pair<size_t, size_t>>> cleared_regions_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_PROFILER_PROFILER_HEAP_TRACKER_H_
