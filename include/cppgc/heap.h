// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_HEAP_H_
#define INCLUDE_CPPGC_HEAP_H_

#include <memory>

#include "include/cppgc/type-traits.h"
#include "include/cppgc/visitor.h"
#include "include/v8config.h"

namespace cppgc {

namespace internal {

class Heap;

template <typename T>
class PrefinalizerRegistration;

}  // namespace internal

class V8_EXPORT Heap {
 public:
  static std::unique_ptr<Heap> Create();

  virtual ~Heap() = default;

  template <typename T>
  static bool IsHeapObjectAlive(const T* object) {
    return IsHeapObjectAliveImpl(
        TraceTrait<T>::GetTraceDescriptor(object).base_object_payload);
  }

  static Heap* GetCurrentHeap(const void*) { return current_heap_; }

 private:
  Heap() = default;

  using PreFinalizerCallback = bool (*)(void*);
  struct PreFinalizer {
    void* object_;
    PreFinalizerCallback callback_;

    bool operator==(const PreFinalizer& other);
  };

  void RegisterPrefinalizer(PreFinalizer prefinalzier);

  // Assumes given address is the start of the object.
  static bool IsHeapObjectAliveImpl(const void*);

  // TODO(chromium:1056170): Remove current_heap_ and GetCurrentHeap() when
  // page backend is available.
  static Heap* current_heap_;

  friend class internal::Heap;
  template <typename T>
  friend class internal::PrefinalizerRegistration;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_HEAP_H_
