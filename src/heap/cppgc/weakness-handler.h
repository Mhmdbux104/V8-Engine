// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_WEAKNESS_HANDLER_H_
#define V8_HEAP_CPPGC_WEAKNESS_HANDLER_H_

#include "src/heap/cppgc/stats-collector.h"
#include "src/heap/cppgc/weakness-worklists.h"

namespace cppgc {
namespace internal {

class V8_EXPORT_PRIVATE WeaknessHandler {
 public:
  explicit WeaknessHandler(StatsCollector* stats_collector)
      : stats_collector_(stats_collector) {}
  void ProcessWeakness();

  WeaknessWorklists& weakness_worklists() { return weakness_worklists_; }

 private:
  StatsCollector* stats_collector_;
  WeaknessWorklists weakness_worklists_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_WEAKNESS_HANDLER_H_
