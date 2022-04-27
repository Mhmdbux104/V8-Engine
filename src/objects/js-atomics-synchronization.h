// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_H_
#define V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_H_

#include <atomic>

#include "src/execution/thread-id.h"
#include "src/objects/js-objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-atomics-synchronization-tq.inc"

// A non-recursive mutex that is exposed to JS.
//
// It has the following properties:
//   - Slim. Lock state is 4 bytes when V8_SANDBOXED_EXTERNAL_POINTERS, and
//     sizeof(void*) otherwise. Owner thread is an additional 4 bytes.
//   - Fast when uncontended: a single weak CAS.
//   - Moving GC safe. It uses an index into the shared Isolate's external
//     pointer table to store a queue of sleeping threads.
//
// This mutex manages its own queue of waiting threads under contention. The
// algorithm is inspired by WebKit's ParkingLot.
class JSAtomicsMutex
    : public TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex, JSObject> {
 public:
  DECL_CAST(JSAtomicsMutex)
  DECL_PRINTER(JSAtomicsMutex)
  EXPORT_DECL_VERIFIER(JSAtomicsMutex)

  static Handle<JSAtomicsMutex> Create(Isolate* isolate);

  // Lock the mutex, blocking if it's currently owned by another thread.
  inline void Lock(Isolate* requester);

  V8_WARN_UNUSED_RESULT inline bool TryLock();

  inline void Unlock();

  inline bool IsCurrentThreadOwner(AcquireLoadTag tag);

  static constexpr int kEndOfTaggedFieldsOffset = JSObject::kHeaderSize;
  class BodyDescriptor;

  TQ_OBJECT_CONSTRUCTORS(JSAtomicsMutex)

 private:
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  using StateT = uint32_t;
#else
  using StateT = uintptr_t;
#endif

  static constexpr StateT kUnlocked = 0;
  static constexpr StateT kLockedUncontended = 1;

  static constexpr StateT kIsLockedBit = 1;
  static constexpr StateT kIsWaiterQueueLockedBit = 1 << 1;
  static constexpr int kWaiterQueuePayloadShift = 2;

  inline bool TryLockExplicitAssumeUncontended(std::atomic<StateT>* state);
  inline bool TryUnlockExplicitAssumeUncontended(std::atomic<StateT>* state);

  bool TryLockExplicit(std::atomic<StateT>* state, StateT expected);
  bool TryLockWaiterQueueExplicit(std::atomic<StateT>* state, StateT expected);

  inline void SetCurrentThreadAsOwner(ReleaseStoreTag tag);
  inline void ClearOwnerThread(ReleaseStoreTag tag);

  inline std::atomic<StateT>* AtomicStatePtr();
  inline std::atomic<int32_t>* AtomicOwnerThreadIdPtr();

  void LockSlow(Isolate* requester, std::atomic<StateT>* state);
  void UnlockSlow(std::atomic<StateT>* state);

  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex, JSObject>::state;
  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex, JSObject>::set_state;
  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex,
                                      JSObject>::owner_thread_id;
  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex,
                                      JSObject>::set_owner_thread_id;
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_H_
