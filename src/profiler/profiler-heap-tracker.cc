// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/profiler/profiler-heap-tracker.h"
#include "src/profiler/cpu-profiler.h"

namespace v8 {
namespace internal {

void ProfilerHeapTracker::ClearRegions(std::shared_ptr<RegionList const> regions) {
  for (auto* observer : observers_) {
    observer->ClearRegions(regions);
  }
}

}  // namespace internal
}  // namespace v8
