// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_WORKSTEALING_MARKING_DEQUE_
#define V8_HEAP_WORKSTEALING_MARKING_DEQUE_

#include <cstddef>
#include <vector>

#include "include/v8-platform.h"
#include "src/base/logging.h"
#include "src/base/macros.h"
#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/v8.h"

namespace v8 {
namespace internal {

class HeapObject;

class StackSegment {
 public:
  static const int kNumEntries = 32;

  StackSegment() : index_(0) {}

  bool Push(HeapObject* object) {
    if (IsFull()) return false;

    objects_[index_++] = object;
    return true;
  }

  bool Pop(HeapObject** object) {
    if (IsEmpty()) return false;

    *object = objects_[--index_];
    return true;
  }

  size_t Size() { return index_; }
  bool IsEmpty() { return index_ == 0; }
  bool IsFull() { return index_ == kNumEntries; }
  void Clear() { index_ = 0; }

 private:
  size_t index_;
  HeapObject* objects_[kNumEntries];
};

// A work stealing bag based on segment. Each thread gets private push and pop
// segments. When the pop segment is empty, it is swapped with the push segment.
// Full push segments are published to a global pool of segments and replaced
// with an empty segment.
class WorkStealingMarkingDeque {
 public:
  static const int kMaxNumTasks = 4;

  WorkStealingMarkingDeque() : counter_(0), tag_(0) {
    for (int i = 0; i < kMaxNumTasks; i++) {
      private_push_segment_[i] = new StackSegment();
      private_pop_segment_[i] = new StackSegment();
    }
  }

  void ResetBarrier(size_t num_tasks) {
    num_tasks_ = num_tasks;
    counter_ = num_tasks_;
    tag_ = 0;
  }

  ~WorkStealingMarkingDeque() {
    for (int i = 0; i < kMaxNumTasks; i++) {
      CHECK(private_push_segment_[i]->IsEmpty());
      CHECK(private_pop_segment_[i]->IsEmpty());
      delete private_push_segment_[i];
      if (private_pop_segment_[i]) delete private_pop_segment_[i];
    }
  }

  bool Push(int task_id, HeapObject* object) {
    DCHECK_LT(task_id, num_tasks_);
    DCHECK_NOT_NULL(private_push_segment_[task_id]);
    if (!private_push_segment_[task_id]->Push(object)) {
      base::LockGuard<base::Mutex> guard(&lock_);
      global_pool_.push_back(private_push_segment_[task_id]);
      private_push_segment_[task_id] = new StackSegment();
      bool success = private_push_segment_[task_id]->Push(object);
      USE(success);
      DCHECK(success);
      NotifyPublish();
    }
    return true;
  }

  bool Pop(int task_id, HeapObject** object) {
    DCHECK_LT(task_id, kMaxNumTasks);
    DCHECK_NOT_NULL(private_pop_segment_[task_id]);
    if (!private_pop_segment_[task_id]->Pop(object)) {
      if (!private_push_segment_[task_id]->IsEmpty()) {
        StackSegment* tmp = private_pop_segment_[task_id];
        private_pop_segment_[task_id] = private_push_segment_[task_id];
        private_push_segment_[task_id] = tmp;
      } else {
        base::LockGuard<base::Mutex> guard(&lock_);
        if (global_pool_.empty()) return false;
        delete private_pop_segment_[task_id];
        private_pop_segment_[task_id] = global_pool_.back();
        global_pool_.pop_back();
      }
      bool success = private_pop_segment_[task_id]->Pop(object);
      USE(success);
      DCHECK(success);
    }
    return true;
  }

  bool IsLocalEmpty(int task_id) {
    return private_pop_segment_[task_id]->IsEmpty() &&
           private_push_segment_[task_id]->IsEmpty();
  }
  bool IsGlobalEmpty() {
    base::LockGuard<base::Mutex> guard(&lock_);
    return global_pool_.empty();
  }

  // Returns true if there are more objects to process, and false otherwise. May
  // block, effectively waiting for more objects to process.
  bool WaitForMoreObjects(double* time_blocked) {
    if (!IsGlobalEmpty()) return true;
    // Implements a regular barrier that can be reset while tasks are waiting.
    bool was_final = false;
    lock_.Lock();
    CHECK_GE(counter_, 1);
    size_t saved_tag = tag_;
    counter_--;
    if (counter_ == 0) {
      condition_.NotifyAll();
      was_final = true;
    } else {
      // 'counter_ > 0' is used to protected against spurious wakeups. However,
      // in the case that the barrier is reset, the counter_ will also not be 0,
      // so we need to fall through in that case.
      const double before_barrier =
          V8::GetCurrentPlatform()->MonotonicallyIncreasingTime() *
          static_cast<double>(base::Time::kMillisecondsPerSecond);
      while (counter_ > 0 && saved_tag == tag_) {
        condition_.Wait(&lock_);
      }
      const double after_barrier =
          V8::GetCurrentPlatform()->MonotonicallyIncreasingTime() *
          static_cast<double>(base::Time::kMillisecondsPerSecond);
      *time_blocked += after_barrier - before_barrier;
      was_final = counter_ == 0;
    }
    lock_.Unlock();
    return !was_final;
  }

 private:
  void NotifyPublish() {
    // Needs to hold the lock.
    counter_ = num_tasks_;
    tag_++;
    condition_.NotifyAll();
  }

  size_t num_tasks_;
  StackSegment* private_pop_segment_[kMaxNumTasks];
  StackSegment* private_push_segment_[kMaxNumTasks];
  base::Mutex lock_;
  std::vector<StackSegment*> global_pool_;
  // Barrier
  size_t counter_;
  size_t tag_;
  base::ConditionVariable condition_;
};

class LocalWorkStealingMarkingDeque {
 public:
  LocalWorkStealingMarkingDeque(WorkStealingMarkingDeque* deque, int task_id)
      : deque_(deque), task_id_(task_id) {}

  // Pushes an object onto the marking deque.
  bool Push(HeapObject* object) { return deque_->Push(task_id_, object); }

  // Pops an object onto the marking deque.
  bool Pop(HeapObject** object) { return deque_->Pop(task_id_, object); }

  // Returns true if the marking deque is empty. Note that there might still
  // be elements cached for other tasks if executed in a concurrent setting.
  bool IsEmpty() {
    return deque_->IsLocalEmpty(task_id_) && deque_->IsGlobalEmpty();
  }

  // Blocks if there are no more objects available. Returns execution with
  // |true| once new objects are available and |false| otherwise.
  bool WaitForMoreObjects(double* time_blocked) {
    return deque_->WaitForMoreObjects(time_blocked);
  }

 private:
  WorkStealingMarkingDeque* deque_;
  int task_id_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_WORKSTEALING_MARKING_DEQUE_
