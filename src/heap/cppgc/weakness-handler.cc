
// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/weakness-handler.h"

#include "src/heap/cppgc/heap-base.h"
#include "src/heap/cppgc/stats-collector.h"

namespace cppgc {
namespace internal {

void WeaknessHandler::ProcessWeakness() {
  StatsCollector::EnabledScope stats_scope(stats_collector_,
                                           StatsCollector::kAtomicWeak);

  // Call weak callbacks on objects that may now be pointing to dead objects.
  WeaknessWorklists::WeakCallbackItem item;
  LivenessBroker broker = LivenessBrokerFactory::Create();
  WeaknessWorklists::WeakCallbackWorklist::Local local(
      weakness_worklists_.weak_callback_worklist());
  while (local.Pop(&item)) {
    item.callback(broker, item.parameter);
  }
  DCHECK(local.IsLocalAndGlobalEmpty());
}

}  // namespace internal
}  // namespace cppgc
