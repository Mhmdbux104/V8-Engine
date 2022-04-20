// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_INL_H_
#define V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_INL_H_

#include "src/heap/heap-write-barrier-inl.h"
#include "src/objects/js-atomics-synchronization.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-atomics-synchronization-tq-inl.inc"

TQ_OBJECT_CONSTRUCTORS_IMPL(JSAtomicsMutex)

CAST_ACCESSOR(JSAtomicsMutex)

void JSAtomicsMutex::Lock() {
  GetWordMutex()->Lock();
  set_owner_thread_id(ThreadId::Current().ToInteger());
}

bool JSAtomicsMutex::TryLock() {
  if (GetWordMutex()->TryLock()) {
    set_owner_thread_id(ThreadId::Current().ToInteger());
    return true;
  }
  return false;
}

void JSAtomicsMutex::Unlock() {
  set_owner_thread_id(ThreadId::Invalid().ToInteger());
  GetWordMutex()->Unlock();
}

bool JSAtomicsMutex::IsCurrentThreadOwner() const {
  return owner_thread_id() == ThreadId::Current().ToInteger();
}

base::parking_lot::WordMutex* JSAtomicsMutex::GetWordMutex() {
  uintptr_t* mutex_word_ptr =
      reinterpret_cast<uintptr_t*>(field_address(kMutexWordOffset));
  return base::parking_lot::WordMutex::FromExternalStorage(
      base::AsAtomicPtr(mutex_word_ptr));
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_ATOMICS_SYNCHRONIZATION_INL_H_
