// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_MICROTASK_QUEUE_H_
#define V8_OBJECTS_MICROTASK_QUEUE_H_

#include "src/objects.h"
#include "src/objects/microtask.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

// This class manages queued Microtasks together with
// Isolate::total_incoming_microtask_count and |incoming_microtasks| on the
// roots.
//
// Implementation note:
//   When a Microtask is enqueued, it's stored to global |incoming_microtasks|
//   regardless the target MicrotaskQueues. The number of Microtasks in
//   |incoming_microtasks| for individual MicrotaskQueue is tracked by
//   |incoming_microtask|, and the sum of them is tracked by
//   |total_incoming_microtask_count|. Microtasks in |incoming_microtasks| are
//   eventually delivered to |queue|, or run directly from |incoming_microtasks|
//   on a fast path.
//   To run Microtasks in a MicrotasksQueue, run Microtasks in |queue| first,
//   then scan |incoming_microtasks| to deliver each items to the associated
//   MicrotaskQueues in bulk.
class V8_EXPORT_PRIVATE MicrotaskQueue : public Struct {
 public:
  DECL_CAST(MicrotaskQueue)
  DECL_VERIFIER(MicrotaskQueue)
  DECL_PRINTER(MicrotaskQueue)

  // A FixedArray that the queued microtasks are stored.
  // The first |pending_microtask_count| slots contains Microtask instance
  // for each, and followings are undefined_value if any.
  DECL_ACCESSORS(queue, FixedArray)

  // The number of microtasks queued in |queue|. This must be less or equal to
  // the length of |queue|.
  DECL_INT_ACCESSORS(pending_microtask_count)

  // The number of microtasks stored in |incoming_queue| for this MicrotaskQueue
  // instance.
  DECL_INT_ACCESSORS(incoming_microtask_count)

  // These are used temporaliry in RunMicrotasks builtin. The values are -1
  // outside of RunMicrotasks.
  DECL_INT_ACCESSORS(bucket_begin)
  DECL_INT_ACCESSORS(bucket_current)

  // Enqueues |microtask|. The microtask will be delivered to
  // `microtask.microtask_queue()`, and will run on
  // MicrotaskQueue::RunMicrotasks for the associated |microtask_queue|.
  static void EnqueueMicrotask(Isolate* isolate,
                               Handle<Microtask> microtask);

  // Runs all enqueued microtasks associated to |microtask_queue|.
  static void RunMicrotasks(Handle<MicrotaskQueue> microtask_queue);

  static constexpr int kMinimumQueueCapacity = 8;

  static const int kQueueOffset = Struct::kHeaderSize;
  static const int kPendingMicrotaskCountOffset = kQueueOffset + kPointerSize;
  static const int kIncomingMicrotaskCountOffset =
      kPendingMicrotaskCountOffset + kPointerSize;
  static const int kBucketBeginOffset =
      kIncomingMicrotaskCountOffset + kPointerSize;
  static const int kBucketCurrentOffset = kBucketBeginOffset + kPointerSize;
  static const int kSize = kBucketCurrentOffset + kPointerSize;

 private:
  DISALLOW_IMPLICIT_CONSTRUCTORS(MicrotaskQueue);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_QUEUE_H_
