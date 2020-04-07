// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_PREFINALIZER_H_
#define INCLUDE_CPPGC_PREFINALIZER_H_

#include "include/cppgc/heap.h"
#include "include/cppgc/macros.h"

namespace cppgc {

namespace internal {

template <typename T>
class PrefinalizerRegistration final {
  DISALLOW_NEW();

 public:
  explicit PrefinalizerRegistration(T* self) {
    static_assert(sizeof(&T::InvokePreFinalizer) > 0,
                  "USING_PRE_FINALIZER(T) must be defined.");

    // TODO(chromium:1056170): Repalce with getting the Heap through the page
    // backend.
    cppgc::Heap::GetCurrentHeap()->RegisterPrefinalizer(
        {self, T::InvokePreFinalizer});
  }
};

}  // namespace internal

#define USING_PRE_FINALIZER(Class, preFinalizer)                            \
 public:                                                                    \
  static bool InvokePreFinalizer(void* object) {                            \
    static_assert(internal::IsGarbageCollectedTypeV<Class>,                 \
                  "Only garbage collected objects can have prefinalizers"); \
    Class* self = reinterpret_cast<Class*>(object);                         \
    if (Heap::IsHeapObjectAlive(self)) return false;                        \
    self->Class::preFinalizer();                                            \
    return true;                                                            \
  }                                                                         \
                                                                            \
 private:                                                                   \
  internal::PrefinalizerRegistration<Class> prefinalizer_dummy_{this};      \
  friend class internal::__thisIsHereToForceASemicolonAfterThisMacro

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_PREFINALIZER_H_
