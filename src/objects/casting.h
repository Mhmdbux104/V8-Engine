// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_CASTING_H_
#define V8_OBJECTS_CASTING_H_

#include "src/base/logging.h"
#include "src/objects/heap-object.h"
#include "src/objects/objects.h"

namespace v8::internal {

template <typename T>
struct DowncastTraits {
  template <typename U>
  static bool AllowFrom(const U&) {
    static_assert(sizeof(U) == 0, "no downcast traits specialization for T");
    UNREACHABLE();
  }
};

// Casts and conversions.

template <typename Derived, typename Base>
inline bool IsA(const Base& from) {
  return DowncastTraits<Derived>::AllowFrom(from);
}

template <typename Derived, typename Base>
inline bool IsA(const Handle<Base>& from) {
  return IsA<Derived>(*from);
}

template <typename Derived, typename Base>
Derived To(Base);

template <typename Derived, typename Base>
inline Handle<Derived> To(Handle<Base> from) {
  DCHECK(IsA<Derived>(from));
  return Handle<Derived>::cast(from);
}

// TODO(mlippautz): Auto-generate.
template <>
inline HeapObject To(Object from) {
  DCHECK(IsA<HeapObject>(from));
  // TODO(mlippautz): Directly construct to avoid ::cast().
  return HeapObject::cast(from);
}

// TODO(mlippautz): Check if MaybeHandle::is_null() is optimized away behind the
// IsA<>() branch.
template <typename Derived, typename Base>
inline MaybeHandle<Derived> DynamicTo(Handle<Base> from) {
  if (IsA<Derived>(from)) {
    return from;
  }
  return MaybeHandle<Derived>();
}

template <typename Derived, typename Base>
inline bool DynamicTo(Handle<Base> from, Handle<Derived>* to) {
  if (IsA<Derived>(from)) {
    to->PatchValue(To<Derived>(*from));
    return true;
  }
  return false;
}

// V8 object type specializations

template <>
struct DowncastTraits<HeapObject> {
  static bool AllowFrom(const Object& object) { return object.IsStrong(); }
};

}  // namespace v8::internal

#endif  // V8_OBJECTS_CASTING_H_
