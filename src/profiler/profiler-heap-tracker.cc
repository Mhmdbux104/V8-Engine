// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/profiler/profiler-heap-tracker.h"
#include "src/profiler/cpu-profiler.h"

namespace v8 {
namespace internal {

void ProfilerHeapTracker::ClearRegions(
    std::shared_ptr<FreeRegionList const> regions) {
  base::MutexGuard guard(&observers_mutex_);
  for (auto* observer : observers_) {
    observer->OnRegionsFreed(regions);
  }
}

void ProfilerHeapTracker::AddObserver(ProfilerHeapObserver* observer) {
  base::MutexGuard guard(&observers_mutex_);
  observers_.insert(observer);
}

void ProfilerHeapTracker::RemoveObserver(ProfilerHeapObserver* observer) {
  base::MutexGuard guard(&observers_mutex_);
  observers_.erase(observer);
}

bool ProfilerHeapTracker::HasObservers() {
  base::MutexGuard guard(&observers_mutex_);
  return observers_.size() > 0;
}

}  // namespace internal
}  // namespace v8
