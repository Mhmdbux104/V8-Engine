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

class MicrotaskQueue : public Struct {
 public:
  DECL_CAST(MicrotaskQueue)
  DECL_VERIFIER(MicrotaskQueue)
  DECL_PRINTER(MicrotaskQueue)

  DECL_INT_ACCESSORS(pending_microtask_count);
  DECL_ACCESSORS(pending_microtasks, FixedArray);
  DECL_ACCESSORS(microtasks_completed_callbacks, FixedArray);

  DECL_INT_ACCESSORS(microtask_scope_depth);
  DECL_BOOLEAN_ACCESSORS(is_running);

  DECL_INT_ACCESSORS(bit_field);

  static const int kPendingMicrotaskCountOffset = HeapObject::kHeaderSize;
  static const int kPendingMicrotasksOffset =
      kPendingMicrotaskCountOffset + kPointerSize;
  static const int kMicrotasksCompletedCallbacksOffset =
      kPendingMicrotasksOffset + kPointerSize;
  static const int kMicrotaskScopeDepthOffset =
      kMicrotasksCompletedCallbacksOffset + kPointerSize;
  static const int kBitFieldOffset = kMicrotaskScopeDepthOffset + kPointerSize;
  static const int kSize = kBitFieldOffset + kPointerSize;

#define MICROTASK_QUEUE_BIT_FIELD_FIELDS(V, _) V(IsRunningBit, bool, 1, _)
  DEFINE_BIT_FIELDS(MICROTASK_QUEUE_BIT_FIELD_FIELDS)
#undef MICROTASK_QUEUE_BIT_FIELD_FIELDS

  void EnqueueMicrotask(Isolate* isolate, Handle<Microtask> microtask);
  void RunMicrotasks(Isolate* isolate);

  void AddMicrotasksCompletedCallback(
      Isolate* isolate, MicrotasksCompletedCallbackWithData callback,
      void* data);
  void RemoveMicrotasksCompletedCallback(
      Isolate* isolate, MicrotasksCompletedCallbackWithData callback,
      void* data);
  void FireMicrotasksCompletedCallbacks(Isolate* isolate);

 private:
  friend class Factory;
  DISALLOW_IMPLICIT_CONSTRUCTORS(MicrotaskQueue);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_QUEUE_H_
