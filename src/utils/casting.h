// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UTILS_CASTING_H_
#define V8_UTILS_CASTING_H_

#include "src/base/logging.h"

namespace v8::internal {

// TODO(mlippautz): Documentation.
template <typename T>
struct DowncastTraits {
  template <typename U>
  static bool AllowFrom(const U&) {
    static_assert(sizeof(U) == 0, "no downcast traits specialization for T");
    UNREACHABLE();
  }
};

// Casting helpers for regular C++ objects. Casts are guarded by
// `DowncastTraits`.

template <typename Derived, typename Base>
inline bool IsA(const Base& from) {
  return DowncastTraits<Derived>::AllowFrom(from);
}

template <typename Derived, typename Base>
inline Derived& To(Base& from) {
  DCHECK(IsA<Derived>(from));
  return static_cast<Derived&>(from);
}

template <typename Derived, typename Base>
inline Derived* To(Base* from) {
  DCHECK_NOT_NULL(from);
  DCHECK(IsA<Derived>(*from));
  return static_cast<Derived*>(from);
}

template <typename Derived, typename Base>
inline Derived& DynamicTo(Base& from) {
  if (IsA<Derived>(from)) {
    return To<Derived>(from);
  }
  return nullptr;
}

template <typename Derived, typename Base>
inline Derived* DynamicTo(Base* from) {
  if (from && IsA<Derived>(*from)) {
    return To<Derived>(from);
  }
  return nullptr;
}

}  // namespace v8::internal

#endif  // V8_UTILS_CASTING_H_
