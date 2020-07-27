// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/allocation-observer.h"

#include "src/heap/heap.h"
#include "src/heap/spaces.h"

namespace v8 {
namespace internal {

void AllocationCounter::AddAllocationObserver(AllocationObserver* observer) {
  allocation_observers_.push_back(observer);
  intptr_t step_size = observer->GetNextStepSize();
  size_t target_counter = current_counter_ + step_size;
  target_counters_[observer] = current_counter_ + step_size;

  if (allocation_observers_.size() == 1) {
    DCHECK_EQ(current_counter_, next_counter_);
    next_counter_ = target_counter;
  } else {
    size_t missing_bytes = next_counter_ - current_counter_;
    next_counter_ =
        current_counter_ + Min(static_cast<intptr_t>(missing_bytes), step_size);
  }
}

void AllocationCounter::RemoveAllocationObserver(AllocationObserver* observer) {
  auto it = std::find(allocation_observers_.begin(),
                      allocation_observers_.end(), observer);
  DCHECK(allocation_observers_.end() != it);
  allocation_observers_.erase(it);

  if (allocation_observers_.size() == 0) {
    prev_counter_ = current_counter_ = next_counter_ = 0;
  } else {
    size_t step_size = 0;

    for (AllocationObserver* observer : allocation_observers_) {
      size_t target_counter = target_counters_[observer];
      size_t left_in_step = target_counter - current_counter_;
      step_size = step_size ? Min(step_size, left_in_step) : left_in_step;
    }

    next_counter_ = current_counter_ + step_size;
  }
}

void AllocationCounter::NotifyBytes(size_t allocated) {
  if (!IsActive()) {
    return;
  }

  DCHECK_LT(allocated, next_counter_ - current_counter_);
  current_counter_ += allocated;
}

void AllocationCounter::NotifyObject(Address soon_object, size_t object_size) {
  if (!IsActive()) {
    return;
  }

  DCHECK_GE(object_size, next_counter_ - current_counter_);
  DCHECK(!heap_->allocation_step_in_progress());
  heap_->set_allocation_step_in_progress(true);
  DCHECK(soon_object);
  heap_->CreateFillerObjectAt(soon_object, static_cast<int>(object_size),
                              ClearRecordedSlots::kNo);
  size_t step_size = 0;
  bool step_run = false;
  for (AllocationObserver* observer : allocation_observers_) {
    size_t target_counter = target_counters_[observer];

    if (target_counter - current_counter_ <= object_size) {
      observer->Step(static_cast<int>(current_counter_ - prev_counter_),
                     soon_object, object_size);
      size_t observer_step_size = observer->GetNextStepSize();
      target_counter = target_counters_[observer] =
          current_counter_ + object_size + observer_step_size;
      step_run = true;
    }

    size_t left_in_step = target_counter - current_counter_;
    step_size = step_size ? Min(step_size, left_in_step) : left_in_step;
  }
  CHECK(step_run);
  heap_->set_allocation_step_in_progress(false);

  prev_counter_ = current_counter_;
  next_counter_ = current_counter_ + step_size;
}

PauseAllocationObserversScope::PauseAllocationObserversScope(Heap* heap)
    : heap_(heap) {
  DCHECK_EQ(heap->gc_state(), Heap::NOT_IN_GC);

  for (SpaceIterator it(heap_); it.HasNext();) {
    it.Next()->PauseAllocationObservers();
  }
}

PauseAllocationObserversScope::~PauseAllocationObserversScope() {
  for (SpaceIterator it(heap_); it.HasNext();) {
    it.Next()->ResumeAllocationObservers();
  }
}

}  // namespace internal
}  // namespace v8
