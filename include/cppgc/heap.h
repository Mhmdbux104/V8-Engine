// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_HEAP_H_
#define INCLUDE_CPPGC_HEAP_H_

#include <memory>
#include <vector>

#include "cppgc/common.h"
#include "cppgc/custom-space.h"
#include "v8config.h"  // NOLINT(build/include_directory)

namespace cppgc {
namespace internal {
class Heap;
}  // namespace internal

class V8_EXPORT Heap {
 public:
  /**
   * Specifies the stack state the embedder is in.
   */
  using StackState = EmbedderStackState;

  /**
   * GC scheduling specifies when garbage collections are invoked.
   */
  enum class GCScheduling {
    /**
     * Default scheduling leaves it up to the garbage collector when to invoke
     * a collection. Examples:
     * - Allocation;
     * - Task invocations through cppgc::Platform;
     */
    kDefault,
    /**
     * Only schedules garbage collections through tasks via Platform. Garbage
     * collections executed through non-nestable tasks (if supported) are
     * executed with StackState::kNoHeapPointers.
     */
    kTasksOnly,
  };

  /**
   * Constraints for a Heap setup.
   */
  struct ResourceConstraints {
    /**
     * Growing factor for heap sizing. The growing factor specifies how much
     * the heap is allowed to grow before triggering a garbage collection.
     *
     * Default: GC internal growing heuristics.
     */
    double fixed_growing_factor = 0;
    /**
     * Allows the heap to grow to some initial size before triggering garbage
     * collections. This is useful when it is known that applications need
     * a certain minimum heap to run to avoid repeatedly invoking the garbage
     * collector when growing the heap.
     */
    size_t initial_heap_size = 0;
  };

  struct HeapOptions {
    static HeapOptions Default() { return {}; }

    /**
     * Custom spaces added to heap are required to have indices forming a
     * numbered sequence starting at 0, i.e., their kSpaceIndex must correspond
     * to the index they reside in the vector.
     */
    std::vector<std::unique_ptr<CustomSpaceBase>> custom_spaces;

    /**
     * GC scheduling strategy that should be used.
     */
    GCScheduling growing = GCScheduling::kDefault;

    /**
     * Resource constraints specifying various properties that the internal
     * GC scheduler follows.
     */
    ResourceConstraints resource_constraints;
  };

  static std::unique_ptr<Heap> Create(HeapOptions = HeapOptions::Default());

  virtual ~Heap() = default;

  /**
   * Forces garbage collection.
   *
   * \param source String specifying the source (or caller) triggering a
   *   forced garbage collection.
   * \param reason String specifying the reason for the forced garbage
   *   collection.
   * \param stack_state The embedder stack state, see StackState.
   */
  void ForceGarbageCollectionSlow(
      const char* source, const char* reason,
      StackState stack_state = StackState::kMayContainHeapPointers);

 private:
  Heap() = default;

  friend class internal::Heap;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_HEAP_H_
