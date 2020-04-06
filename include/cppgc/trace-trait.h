// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_TRACE_TRAIT_H_
#define V8_HEAP_CPPGC_TRACE_TRAIT_H_

#include <type_traits>
#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/type_traits.h"

namespace cppgc {

class Visitor;

namespace internal {

template <typename T,
          bool =
              IsGarbageCollectedMixinTypeV<typename std::remove_const<T>::type>>
struct AdjustToBaseTrait;

}  // namespace internal

using TraceCallback = void (*)(Visitor*, const void*);

// TraceDescriptor is used to describe how to trace an object.
struct TraceDescriptor {
  // The adjusted base pointer of the object that should be traced.
  const void* base_object_payload;
  // A callback for tracing the object.
  TraceCallback callback;
};

template <typename T>
struct TraceTrait {
  static TraceDescriptor GetTraceDescriptor(const void* self) {
    return internal::AdjustToBaseTrait<T>::GetTraceDescriptor(
        static_cast<const T*>(self));
  }

  void Trace(Visitor* visitor, const void* self) {
    static_assert(internal::IsTraceableV<T>, "T must have a Trace() method");
    // TODO(chromium:1056170): Remove const_cast when Trace() methods are const.
    static_cast<T*>(const_cast<void*>(self))->Trace(visitor);
  }
};

namespace internal {

template <typename T>
struct AdjustToBaseTrait<T, false> {
  static TraceDescriptor GetTraceDescriptor(const void* self) {
    return {self, TraceTrait<T>::Trace};
  }
};

template <typename T>
struct AdjustToBaseTrait<T, true> {
  static TraceDescriptor GetTraceDescriptor(const void* self) {
    return static_cast<const T*>(self)->GetTraceDescriptor();
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_TRACE_TRAIT_H_
