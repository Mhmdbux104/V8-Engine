// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_COMPACTOR_H_
#define V8_HEAP_CPPGC_COMPACTOR_H_

#include "src/heap/cppgc/compaction-worklists.h"
#include "src/heap/cppgc/garbage-collector.h"
#include "src/heap/cppgc/raw-heap.h"

namespace cppgc {
namespace internal {
namespace subtle {

class V8_EXPORT_PRIVATE Compactor {
 public:
  explicit Compactor(RawHeap*);
  ~Compactor() { DCHECK(!is_enabled_); }

  bool ShouldCompact(GarbageCollector::Config::MarkingType,
                     GarbageCollector::Config::StackState);
  void Initialize();
  void Finish();
  void Cancel();

  CompactionWorklists* compaction_worklists() {
    return compaction_worklists_.get();
  }

  void EnableForNextGCForTesting() { enable_for_next_gc_for_testing_ = true; }

  bool is_enabled() const { return is_enabled_; }

 private:
  // Freelist size threshold that must be exceeded before compaction
  // should be considered.
  static constexpr size_t kFreeListSizeThreshold = 512 * 1024;

  RawHeap* heap_;
  // Compactor does not own the compactable spaces. The heap owns all spaces.
  std::vector<NormalPageSpace*> compactable_spaces_;

  std::unique_ptr<CompactionWorklists> compaction_worklists_;

  bool is_enabled_ = false;

  bool enable_for_next_gc_for_testing_ = false;
};

}  // namespace subtle
}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_COMPACTOR_H_
