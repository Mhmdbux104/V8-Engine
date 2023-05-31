// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_CASTING_H_
#define V8_OBJECTS_CASTING_H_

#include "src/objects/hash-table.h"
#include "src/objects/heap-object.h"
#include "src/objects/object-list-macros.h"
#include "src/objects/objects.h"
#include "src/utils/casting.h"

namespace v8::internal {

template <>
struct DowncastTraits<Smi> {
  static constexpr bool AllowFrom(const Tagged<Smi>&) { return true; }
  static constexpr bool AllowFrom(const Tagged<HeapObject>&) { return false; }
  static bool AllowFrom(const Tagged<Object>& tagged) {
    return tagged.ToRawPtr().IsSmi();
  }
};

template <>
struct DowncastTraits<HeapObject> {
  static constexpr bool AllowFrom(const Tagged<Smi>&) { return false; }
  static constexpr bool AllowFrom(const Tagged<HeapObject>& tagged) {
    return true;
  }
  static bool AllowFrom(const Tagged<Object>& tagged) {
    return tagged.ToRawPtr().IsHeapObject();
  }
};

template <typename Derived, typename Base>
constexpr Tagged<Derived> Cast(Tagged<Base> other) {
  static_assert(std::is_convertible_v<Derived*, Base*> ||
                std::is_convertible_v<Base*, Derived*>);
  DCHECK(IsA<Derived>(other));
  return Tagged<Derived>(Derived::cast(*other).ptr());
}

template <typename Derived, typename Base>
constexpr Tagged<Derived> Cast(Base other) {
  return Cast<Derived>(Tagged<Base>(other));
}

template <typename Derived, typename Base>
constexpr Tagged<Derived> UncheckedCast(Tagged<Base> other) {
  // Don't check incoming type for unchecked casts, in case the object
  // definitions are not available.
  return Tagged<Derived>((*other).ptr());
}

}  // namespace v8::internal

#endif  // V8_OBJECTS_CASTING_H_
