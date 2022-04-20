// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_H_
#define V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_H_

#include "src/base/parking-lot/word-mutex.h"
#include "src/execution/thread-id.h"
#include "src/objects/js-objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-atomics-synchronization-tq.inc"

class JSAtomicsMutex
    : public TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex, JSObject> {
 public:
  DECL_CAST(JSAtomicsMutex)
  DECL_PRINTER(JSAtomicsMutex)
  EXPORT_DECL_VERIFIER(JSAtomicsMutex)

  static Handle<JSAtomicsMutex> Create(Isolate* isolate);

  inline void Lock();

  V8_WARN_UNUSED_RESULT inline bool TryLock();

  inline void Unlock();

  inline bool IsCurrentThreadOwner() const;

  static constexpr int kEndOfTaggedFieldsOffset = JSObject::kHeaderSize;
  class BodyDescriptor;

  TQ_OBJECT_CONSTRUCTORS(JSAtomicsMutex)

 private:
  inline base::parking_lot::WordMutex* GetWordMutex();

  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex, JSObject>::mutex_word;
  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex, JSObject>::set_mutex_word;
  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex,
                                      JSObject>::owner_thread_id;
  using TorqueGeneratedJSAtomicsMutex<JSAtomicsMutex,
                                      JSObject>::set_owner_thread_id;
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_H_
