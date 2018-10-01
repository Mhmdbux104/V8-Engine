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

class V8_EXPORT_PRIVATE MicrotaskQueue : public Struct {
 public:
  DECL_CAST(MicrotaskQueue)
  DECL_VERIFIER(MicrotaskQueue)
  DECL_PRINTER(MicrotaskQueue)

  // The number of queued microtasks.
  // Microtasks are stored in the inline ring buffer if the number of tasks are
  // less than or equal to kInlineQueueCapacity. Otherwise, they are stored in
  // |queue|.
  DECL_INT_ACCESSORS(pending_microtask_count)

  // The index of the first item in the inline ring buffer.
  // This member is valid only when pending_microtask_count is in
  // (0, kInlineQueueCapacity].
  DECL_INT_ACCESSORS(inline_queue_head);

  // The accessors to the inline buffer item. The index must be in
  // [0, kInlineQueueCapacity).
  inline Object* inline_buffer_item(int index) const;
  inline void set_inline_buffer_item(
      int index, Object* item, WriteBarrierMode mode = UPDATE_WRITE_BARRIER);

  // A FixedArray that the queued microtasks are stored.
  // The first |pending_microtask_count| slots contains Microtask instance
  // for each, and followings are undefined_value if any.
  DECL_ACCESSORS(queue, FixedArray)

  // Enqueues |microtask| to |microtask_queue|.
  static void EnqueueMicrotask(Isolate* isolate,
                               Handle<MicrotaskQueue> microtask_queue,
                               Handle<Microtask> microtask);

  // Runs all enqueued microtasks.
  static void RunMicrotasks(Handle<MicrotaskQueue> microtask_queue);

  static constexpr int kInlineQueueCapacity = 1 << 3;
  static constexpr int kInlineQueueCapacityMask = kInlineQueueCapacity - 1;

  static const int kPendingMicrotaskCountOffset = kHeaderSize;
  static const int kInlineQueueHeadOffset =
      kPendingMicrotaskCountOffset + kPointerSize;
  static const int kInlineBufferOffset = kInlineQueueHeadOffset + kPointerSize;
  static const int kQueueOffset =
      kInlineBufferOffset + kInlineQueueCapacity * kPointerSize;
  static const int kSize = kQueueOffset + kPointerSize;

 private:
  inline int inline_buffer_offset(int index) const;

  DISALLOW_IMPLICIT_CONSTRUCTORS(MicrotaskQueue);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_QUEUE_H_
