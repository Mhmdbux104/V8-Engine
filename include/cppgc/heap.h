// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_HEAP_H_
#define INCLUDE_CPPGC_HEAP_H_

#include <memory>

#include "include/cppgc/type-traits.h"
#include "include/v8config.h"

namespace cppgc {

namespace internal {

class Heap;

template <typename T>
class PrefinalizerRegistration;

template <typename T, bool = IsGarbageCollectedMixinTypeV<T>>
struct IsHeapObjectAliveTrait;

}  // namespace internal

class V8_EXPORT Heap {
 public:
  static std::unique_ptr<Heap> Create();

  virtual ~Heap() = default;

  template <typename T>
  static bool IsHeapObjectAlive(const T* object) {
    return internal::IsHeapObjectAliveTrait<T>::Get(object);
  }

  static Heap* GetCurrentHeap() { return current_heap_; }

 private:
  Heap() = default;

  using PreFinalizerCallback = bool (*)(void*);
  using PreFinalizer = std::pair<void*, PreFinalizerCallback>;

  void RegisterPrefinalizer(PreFinalizer prefinalzier);

  // Assumes given address is the start of the object.
  static bool IsHeapObjectAliveImpl(const void*);

  // TODO(chromium:1056170): Remove current_heap_ and GetCurrentHeap() when
  // page backend is available.
  static Heap* current_heap_;

  friend class internal::Heap;
  template <typename T, bool>
  friend struct internal::IsHeapObjectAliveTrait;
  template <typename T>
  friend class internal::PrefinalizerRegistration;
};

namespace internal {

template <typename T>
struct IsHeapObjectAliveTrait<T, false> {
  static bool Get(const T* object) {
    return cppgc::Heap::IsHeapObjectAliveImpl(object);
  }
};

template <typename T>
struct IsHeapObjectAliveTrait<T, true> {
  static bool Get(const T* object) {
    const void* object_start = object->GetTraceDescriptor().base_object_payload;
    if (!object_start) {
      // object is a mixin underconstruction
      return true;
    }
    return cppgc::Heap::IsHeapObjectAliveImpl(object_start);
  }
};

}  // namespace internal

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_HEAP_H_
