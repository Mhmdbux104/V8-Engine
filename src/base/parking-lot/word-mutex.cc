// Copyright (C) 2015-2019 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions
// are met:
// 1. Redistributions of source code must retain the above copyright
//    notice, this list of conditions and the following disclaimer.
// 2. Redistributions in binary form must reproduce the above copyright
//    notice, this list of conditions and the following disclaimer in the
//    documentation and/or other materials provided with the distribution.
//
// THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
// EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
// PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
// EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
// PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
// PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
// OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// The original source code covered by the above license above has been
// modified by Google Inc.
// Copyright 2022 the V8 project authors. All rights reserved.

#include "src/base/parking-lot/word-mutex.h"

#include <atomic>

#include "src/base/macros.h"
#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/yield-processor.h"

namespace v8 {
namespace base {
namespace parking_lot {

namespace {
// This data structure serves three purposes:
//
// 1) A parking mechanism for threads that go to sleep. That involves just a
//    system mutex and condition variable.
//
// 2) A queue node for when a thread is on some WordMutex's queue.
//
// 3) The queue head. This is kind of funky. When a thread is the head of a
//    queue, it also serves as the basic queue bookkeeping data structure. When
//    a thread is dequeued, the next thread in the queue takes on the queue
//    head duties.
struct ThreadData {
  // The parking mechanism.
  bool should_park = false;
  Mutex parking_lock;
  ConditionVariable parking_condition;

  // The queue node.
  ThreadData* next_in_queue = nullptr;

  // The queue itself.
  ThreadData* queue_tail = nullptr;
};

}  // namespace

V8_NOINLINE void WordMutex::LockSlow() {
  unsigned spin_count = 0;

  // This magic number turns out to be optimal based on past JikesRVM
  // experiments.
  const unsigned kSpinLimit = 40;

  for (;;) {
    uintptr_t current_word_value = word_.load();

    if (!(current_word_value & kIsLockedBit)) {
      // It's not possible for someone to hold the queue lock while the lock
      // itself is no longer held, since we will only attempt to acquire the
      // queue lock when the lock is held and the queue lock prevents unlock.
      DCHECK(!(current_word_value & kIsQueueLockedBit));
      if (word_.compare_exchange_weak(current_word_value,
                                      current_word_value | kIsLockedBit)) {
        // Success! We acquired the lock.
        return;
      }
    }

    // If there is no queue and we haven't spun too much, we can just try to
    // spin around again.
    if (!(current_word_value & ~kQueueHeadMask) && spin_count < kSpinLimit) {
      spin_count++;
      YIELD_PROCESSOR;
      continue;
    }

    // Need to put ourselves on the queue. Create the queue if one does not
    // exist. This requries owning the queue for a little bit. The lock that
    // controls the queue is itself a spinlock.

    ThreadData me;

    // Reload the current word value, since some time may have passed.
    current_word_value = word_.load();

    // We proceed only if the queue lock is not held, the WordMutex is held, and
    // we succeed in acquiring the queue lock.
    if ((current_word_value & kIsQueueLockedBit) ||
        !(current_word_value & kIsLockedBit) ||
        !word_.compare_exchange_weak(current_word_value,
                                     current_word_value | kIsQueueLockedBit)) {
      YIELD_PROCESSOR;
      continue;
    }

    me.should_park = true;

    // We own the queue. Nobody can enqueue or dequeue until we're done. Also,
    // it's not possible to release the WordMutex while we hold the queue lock.
    ThreadData* queue_head =
        bit_cast<ThreadData*>(current_word_value & ~kQueueHeadMask);
    if (queue_head) {
      // Put this thread at the end of the queue.
      queue_head->queue_tail->next_in_queue = &me;
      queue_head->queue_tail = &me;

      // Release the queue lock.
      current_word_value = word_.load();
      DCHECK(current_word_value & ~kQueueHeadMask);
      DCHECK(current_word_value & kIsQueueLockedBit);
      DCHECK(current_word_value & kIsLockedBit);
      word_.store(current_word_value & ~kIsQueueLockedBit);
    } else {
      // Make this thread be the queue-head.
      queue_head = &me;
      me.queue_tail = &me;

      // Release the queue lock and install ourselves as the head. No need for a
      // CAS loop, since we own the queue lock.
      current_word_value = word_.load();
      DCHECK(~(current_word_value & ~kQueueHeadMask));
      DCHECK(current_word_value & kIsQueueLockedBit);
      DCHECK(current_word_value & kIsLockedBit);
      uintptr_t newWordValue = current_word_value;
      newWordValue |= bit_cast<uintptr_t>(queue_head);
      newWordValue &= ~kIsQueueLockedBit;
      word_.store(newWordValue);
    }

    // At this point everyone who acquires the queue lock will see me on the
    // queue, and anyone who acquires me's lock will see that me wants to park.
    // Note that should_park may have been cleared as soon as the queue lock was
    // released above, but it will happen while the releasing thread holds me's
    // parkingLock.

    {
      MutexGuard guard(&me.parking_lock);
      while (me.should_park) {
        me.parking_condition.Wait(&me.parking_lock);
      }
    }

    DCHECK(!me.should_park);
    DCHECK(!me.next_in_queue);
    DCHECK(!me.queue_tail);

    // Now we can loop around and try to acquire the lock again.
  }
}

V8_NOINLINE void WordMutex::UnlockSlow() {
  // The fast path can fail either because of spurious weak CAS failure, or
  // because someone put a thread on the queue, or the queue lock is held. If
  // the queue lock is held, it can only be because someone *will* enqueue a
  // thread onto the queue.

  // Acquire the queue lock, or release the lock. This loop handles both lock
  // release in case the fast path's weak CAS spuriously failed and it handles
  // queue lock acquisition if there is actually something interesting on the
  // queue.
  for (;;) {
    uintptr_t current_word_value = word_.load();

    DCHECK(current_word_value & kIsLockedBit);

    if (current_word_value == kIsLockedBit) {
      if (word_.compare_exchange_weak(current_word_value, 0)) {
        // The fast path's weak CAS had spuriously failed, and now we succeeded.
        // The lock is unlocked and we're done!
        return;
      }
      // Loop around and try again.
      YIELD_PROCESSOR;
      continue;
    }

    if (current_word_value & kIsQueueLockedBit) {
      YIELD_PROCESSOR;
      continue;
    }

    // If it wasn't just a spurious weak CAS failure and if the queue lock is
    // not held, then there must be an entry on the queue.
    DCHECK(current_word_value & ~kQueueHeadMask);

    if (word_.compare_exchange_weak(current_word_value,
                                    current_word_value | kIsQueueLockedBit)) {
      break;
    }
  }

  uintptr_t current_word_value = word_.load();

  // After we acquire the queue lock, the WordMutex must still be held and the
  // queue must be non-empty. The queue must be non-empty since only the
  // LockSlow() method could have held the queue lock and if it did then it only
  // releases it after putting something on the queue.
  DCHECK(current_word_value & kIsLockedBit);
  DCHECK(current_word_value & kIsQueueLockedBit);
  ThreadData* queue_head =
      bit_cast<ThreadData*>(current_word_value & ~kQueueHeadMask);
  DCHECK(queue_head);

  ThreadData* new_queue_head = queue_head->next_in_queue;
  // Either this was the only thread on the queue, in which case we delete the
  // queue, or there are still more threads on the queue, in which case we
  // create a new queue head.
  if (new_queue_head) {
    new_queue_head->queue_tail = queue_head->queue_tail;
  }

  // Change the queue head, possibly removing it if new_queue_head is null. No
  // need for a CAS loop, since we hold the queue lock and the lock itself so
  // nothing about the lock can change right now.
  current_word_value = word_.load();
  DCHECK(current_word_value & kIsLockedBit);
  DCHECK(current_word_value & kIsQueueLockedBit);
  DCHECK((current_word_value & ~kQueueHeadMask) ==
         bit_cast<uintptr_t>(queue_head));
  uintptr_t new_word_value = current_word_value;
  new_word_value &= ~kIsLockedBit;       // Release the WordMutex.
  new_word_value &= ~kIsQueueLockedBit;  // Release the queue lock.
  new_word_value &= kQueueHeadMask;      // Clear out the old queue head.
  new_word_value |=
      bit_cast<uintptr_t>(new_queue_head);  // Install new queue head.
  word_.store(new_word_value);

  // Now the lock is available for acquisition. But we just have to wake up the
  // old queue head. After that, we're done!

  queue_head->next_in_queue = nullptr;
  queue_head->queue_tail = nullptr;

  // We do this carefully because this may run either before or during the
  // parkingLock critical section in LockSlow().
  {
    // Be sure to hold the lock across our call to NotifyOne() because a
    // spurious wakeup could cause the thread at the head of the queue to exit
    // and delete queue_head.
    MutexGuard guard(&queue_head->parking_lock);
    queue_head->should_park = false;

    // Doesn't matter if we NotifyAll() or NotifyOne() here since the only
    // thread that could be waiting is queue_head.
    queue_head->parking_condition.NotifyOne();
  }

  // The old queue head can now contend for the lock again. We're done!
}

}  // namespace parking_lot
}  // namespace base
}  // namespace v8
