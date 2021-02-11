// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_ALLOCATION_OBSERVER_H_
#define INCLUDE_CPPGC_ALLOCATION_OBSERVER_H_

#include <cstddef>

namespace cppgc {

/**
 * Observer for allocated object size. May be used to implement heap growing
 * heuristics. Implementors may override only the methods that interest them.
 */
class AllocationObserver {
 public:
  /**
   * Threshold for reporting changes in object size. Observers are implemented
   * using virtual calls. Cummulative changes below the threshold are not
   * reported to avoid notifications below reasonably interesting sizes.
   */
  static constexpr size_t kAllocationThresholdBytes = 1024;

  /**
   * Called after observing at least |kAllocationThresholdBytes| changed bytes
   * through allocation or explicit free. Reports both, negative and positive
   * increments, to allow observer to decide whether absolute values or only the
   * deltas is interesting.
   *
   * May trigger GC.
   */
  virtual void AllocatedObjectSizeIncreased(size_t) {}
  virtual void AllocatedObjectSizeDecreased(size_t) {}

  /**
   * Called once per GC cycle when the exact size of allocated object size is
   * known.
   *
   * Must not trigger GC.
   */
  virtual void ResetAllocatedObjectSize(size_t) {}

  /**
   * Called upon allocating/releasing chunks of memory (e.g. pages) that can
   * contain objects.
   *
   * Must not trigger GC.
   */
  virtual void AllocatedSizeIncreased(size_t) {}
  virtual void AllocatedSizeDecreased(size_t) {}
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_ALLOCATION_OBSERVER_H_
