// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_ATOMIC_UTILS_H_
#define V8_HEAP_CPPGC_ATOMIC_UTILS_H_

#include <atomic>

#include "include/v8config.h"

namespace cppgc {
namespace internal {

// TOOD(omerkatz): Replace these casts with std::atomic_ref (C++20) once it
// becomes available.
template <typename T>
V8_INLINE std::atomic<T>* AsAtomicPtr(T* t) {
  return reinterpret_cast<std::atomic<T>*>(t);
}

template <typename T>
V8_INLINE const std::atomic<T>* AsAtomicPtr(const T* t) {
  return reinterpret_cast<const std::atomic<T>*>(t);
}

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_ATOMIC_UTILS_H_
