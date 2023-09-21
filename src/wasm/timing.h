// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_TIMING_H_
#define V8_WASM_WASM_TIMING_H_

#include <atomic>
#include <map>
#include <string>

#include "src/base/platform/time.h"

namespace v8::internal::wasm {

class Timing {
 public:
  struct Entry {
    std::atomic<int64_t> count{0};
    std::atomic<int64_t> us{0};
  };
  Timing(const std::string& name) {
    auto* timings = GetTimingsMap();
    if (timings->count(name)) {
      FATAL("Timing entry already exists: %s", name.c_str());
    }
    entry_ = &(*timings)[name];
  }

  V8_INLINE void Add(base::TimeDelta delta) {
    entry_->count.fetch_add(1, std::memory_order_relaxed);
    entry_->us.fetch_add(delta.InMicroseconds(), std::memory_order_relaxed);
  }

 private:
  struct TimingsMap {
    std::map<std::string, Entry> timings;

    ~TimingsMap() {
      printf("\nTimings:\n");
      for (auto& entry : timings) {
        printf("  # %s: %.1f ms (%.0f events)\n", entry.first.c_str(),
               1e-3 * entry.second.us.load(std::memory_order_relaxed),
               1. * entry.second.count.load(std::memory_order_relaxed));
      }
      printf("\n");
    }
  };

  std::map<std::string, Entry>* GetTimingsMap() {
    static TimingsMap timings_map;
    return &timings_map.timings;
  }

  Entry* entry_;
};

class TimingScope {
 public:
  explicit V8_INLINE TimingScope(Timing& timing)
      : start_(base::TimeTicks::Now()), timing_(&timing) {}

  V8_INLINE ~TimingScope() { timing_->Add(base::TimeTicks::Now() - start_); }

 private:
  const base::TimeTicks start_;
  Timing* const timing_;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_WASM_TIMING_H_
