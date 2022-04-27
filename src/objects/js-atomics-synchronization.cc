// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/macros.h"
#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/yield-processor.h"
#include "src/execution/isolate-inl.h"
#include "src/objects/js-atomics-synchronization-inl.h"

namespace v8 {
namespace internal {

namespace {

// To manage waiting threads, there is a process-wide doubly-linked intrusive
// list per waiter (i.e. mutex or condition variable). There is a per-thread
// node allocated on the stack when the thread goes to sleep during waiting. In
// the case of sandboxed pointers, the access to the on-stack node is indirected
// through the shared Isolate's external pointer table.
class WaiterQueueNode {
 public:
  // Enqueues {new_tail}, mutating {head} to be the new head.
  static void Enqueue(WaiterQueueNode** head, WaiterQueueNode* new_tail) {
    DCHECK_NOT_NULL(head);
    WaiterQueueNode* current_head = *head;
    if (current_head == nullptr) {
      new_tail->next_ = new_tail;
      new_tail->prev_ = new_tail;
      *head = new_tail;
    } else {
      WaiterQueueNode* current_tail = current_head->prev_;
      current_tail->next_ = new_tail;
      current_head->prev_ = new_tail;
      new_tail->next_ = current_head;
      new_tail->prev_ = current_tail;
    }
  }

  // Dequeues a waiter and returns the new head, {head} is mutated to be the new
  // head.
  static WaiterQueueNode* Dequeue(WaiterQueueNode** head) {
    DCHECK_NOT_NULL(head);
    DCHECK_NOT_NULL(*head);
    WaiterQueueNode* current_head = *head;
    WaiterQueueNode* new_head = current_head->next_;
    if (new_head == current_head) {
      *head = nullptr;
    } else {
      WaiterQueueNode* tail = current_head->prev_;
      new_head->prev_ = tail;
      tail->next_ = new_head;
      *head = new_head;
    }
    return current_head;
  }

  void Wait() {
    base::MutexGuard guard(&wait_lock_);
    while (should_wait) {
      wait_cond_var_.Wait(&wait_lock_);
    }
  }

  void Notify() {
    base::MutexGuard guard(&wait_lock_);
    should_wait = false;
    wait_cond_var_.NotifyOne();
  }

  bool should_wait = false;

 private:
  // The queue wraps around, e.g. the head's prev is the tail, and the tail's
  // next is the head.
  WaiterQueueNode* next_ = nullptr;
  WaiterQueueNode* prev_ = nullptr;

  base::Mutex wait_lock_;
  base::ConditionVariable wait_cond_var_;
};

}  // namespace

// static
Handle<JSAtomicsMutex> JSAtomicsMutex::Create(Isolate* isolate) {
  auto* factory = isolate->factory();
  Handle<Map> map = isolate->js_atomics_mutex_map();
  Handle<JSAtomicsMutex> mutex = Handle<JSAtomicsMutex>::cast(
      factory->NewJSObjectFromMap(map, AllocationType::kSharedOld));
  mutex->set_state(kUnlocked);
  mutex->set_owner_thread_id(ThreadId::Invalid().ToInteger());
  return mutex;
}

bool JSAtomicsMutex::TryLockExplicit(std::atomic<StateT>* state,
                                     StateT expected) {
  // Try to lock a possibly contended mutex.
  if (!(expected & kIsLockedBit) &&
      state->compare_exchange_weak(expected, expected | kIsLockedBit)) {
    SetCurrentThreadAsOwner(kReleaseStore);
    return true;
  }
  return false;
}

bool JSAtomicsMutex::TryLockWaiterQueueExplicit(std::atomic<StateT>* state,
                                                StateT expected) {
  // The queue lock can only be acquired on a locked mutex.
  DCHECK(expected & kIsLockedBit);
  // Try to acquire the queue lock.
  if (!(expected & kIsWaiterQueueLockedBit) &&
      state->compare_exchange_weak(expected,
                                   expected | kIsWaiterQueueLockedBit)) {
    return true;
  }
  return false;
}

void JSAtomicsMutex::LockSlow(Isolate* requester, std::atomic<StateT>* state) {
  // Spin for a little bit to try to acquire the lock, so as to be fast under
  // microcontention.
  //
  // The backoff algorithm is copied from PartitionAlloc's SpinningMutex.
  constexpr int kSpinCount = 64;
  constexpr int kMaxBackoff = 16;

  int tries = 0;
  int backoff = 1;
  do {
    StateT current_state = state->load();
    if (TryLockExplicit(state, current_state)) return;

    for (int yields = 0; yields < backoff; yields++) {
      YIELD_PROCESSOR;
      tries++;
    }

    backoff = std::min(kMaxBackoff, backoff << 1);
  } while (tries < kSpinCount);

  WaiterQueueNode this_waiter;

  for (;;) {
    StateT current_state = state->load();
    if (TryLockExplicit(state, current_state)) return;

    // At this point the lock is considered contended, so try to go to sleep and
    // put the requester thread on the waiter queue.
    {
      // Acquire the queue lock, which is itself a spinlock. Also check for the
      // lock having been acquired by another thread.
      StateT current_state = state->load();
      if (!(current_state & kIsLockedBit) ||
          !TryLockWaiterQueueExplicit(state, current_state)) {
        YIELD_PROCESSOR;
        continue;
      }

      // TODO(syg): Support sandboxed pointers.
      // With the queue lock held, enqueue the requester onto the waiter queue.
      this_waiter.should_wait = true;
      WaiterQueueNode* waiter_head =
          bit_cast<WaiterQueueNode*>(current_state >> kWaiterQueuePayloadShift);
      WaiterQueueNode::Enqueue(&waiter_head, &this_waiter);

      // Release the queue lock and install the new waiter queue head.
      DCHECK_EQ(state->load(), current_state | kIsWaiterQueueLockedBit);
      StateT queue_payload = bit_cast<StateT>(waiter_head);
      StateT new_state = queue_payload << kWaiterQueuePayloadShift;
      DCHECK(current_state & kIsLockedBit);
      new_state |= kIsLockedBit;
      DCHECK(!(new_state & kIsWaiterQueueLockedBit));
      state->store(new_state);
    }

    // Wait for another thread to release the lock and wake us up.
    this_waiter.Wait();
  }
}

void JSAtomicsMutex::UnlockSlow(std::atomic<StateT>* state) {
  WaiterQueueNode* waiter_head;

  for (;;) {
    StateT current_state = state->load();

    // To unlock, the mutex must be locked.
    DCHECK(current_state & kIsLockedBit);

    // To wake a sleeping thread, first acquire the queue lock, which is itself
    // a spinlock.
    if (!TryLockWaiterQueueExplicit(state, current_state)) {
      YIELD_PROCESSOR;
      continue;
    }

    DCHECK_EQ(state->load(), current_state | kIsWaiterQueueLockedBit);

    // Get the waiter queue head.
    waiter_head =
        bit_cast<WaiterQueueNode*>(current_state >> kWaiterQueuePayloadShift);

    // We got a waiter to wake up, break out of the loop to do so.
    if (V8_LIKELY(waiter_head != nullptr)) break;

    // Otherwise we don't have a waiter. This can only happen due to spurious
    // weak CAS failure. In that case unlock the queue and try to do a fast
    // unlock again. If it fails again, loop around.
    DCHECK_EQ(kLockedUncontended, current_state & ~kIsWaiterQueueLockedBit);
    state->store(kLockedUncontended);
    if (TryUnlockExplicitAssumeUncontended(state)) return;
  }

  WaiterQueueNode* old_head = WaiterQueueNode::Dequeue(&waiter_head);

  // Release both the lock and the queue lock and also install the new waiter
  // queue head.
  StateT queue_payload = bit_cast<StateT>(waiter_head);
  StateT new_state = queue_payload << kWaiterQueuePayloadShift;
  DCHECK(!(new_state & kIsLockedBit));
  DCHECK(!(new_state & kIsWaiterQueueLockedBit));
  state->store(new_state);
  ClearOwnerThread(kReleaseStore);

  old_head->Notify();
}

}  // namespace internal
}  // namespace v8
