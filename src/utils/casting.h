// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UTILS_CASTING_H_
#define V8_UTILS_CASTING_H_

#include <type_traits>

#include "src/objects/heap-object.h"

namespace v8::internal {

// The file implements casting infrastructure for regular C++ types.
// - Is<>()
// - UncheckedCast<>()
// - Cast<>()
// - CheckedCast<>()
// - DynamicCast<>()
//
// See src/objects/casting.h for the helpers for on-heap types and the various
// handles. The high level syntax and semantics are the same but the
// implementation differs a bit.

// CastTraits<T> is a type trait that defines type checking behaviour for
// tagged object casting. The expected specialization is:
//
//     template<>
//     struct CastTraits<SomeObject> {
//       template<typename From>
//       static bool AllowFrom(const SomeOtherObject& value) {
//         return IsSomeOtherObject(value);
//       }
//     };
template <typename Derived>
struct CastTraits;

template <typename T>
constexpr bool IsOnHeapV8Type =
    std::is_base_of_v<HeapObject, std::remove_pointer_t<T>> ||
    std::is_base_of_v<HeapObjectLayout, std::remove_pointer_t<T>>;

// Is<>() uses `CastTraits<>` to figure out whether a `Derived` is a `Base`.
// This is always true for `nullptr`.
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
bool Is(const Base& from) {
  static_assert(std::is_base_of_v<Base, Derived>);
  return CastTraits<Derived>::AllowFrom(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
bool Is(Base& from) {
  static_assert(std::is_base_of_v<Base, Derived>);
  return CastTraits<Derived>::AllowFrom(const_cast<const Base&>(from));
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
bool Is(const Base* from) {
  static_assert(std::is_base_of_v<Base, Derived>);
  return !from || Is<Derived>(*from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
bool Is(Base* from) {
  static_assert(std::is_base_of_v<Base, Derived>);
  return !from || IsA<Derived>(*from);
}

// `UncheckedCast<>()` performs a cast from `Base` to `Derived` without type
// checks.
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived& UncheckedCast(const Base& from) {
  return static_cast<const Derived&>(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived& UncheckedCast(Base& from) {
  return static_cast<Derived&>(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived* UncheckedCast(const Base* from) {
  return from ? &UncheckedCast<Derived>(*from) : nullptr;
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived* UncheckedCast(Base* from) {
  return from ? &UncheckedCast<Derived>(*from) : nullptr;
}

// `Cast<>()` performs a cast from `Base` to `Derived`. Type checks are
// implemented as DCHECKs.
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived& Cast(const Base& from) {
  DCHECK(Is<Derived>(from));
  return UncheckedCast<const Derived&>(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived* Cast(const Base* from) {
  return from ? &UncheckedCast<Derived>(*from) : nullptr;
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived& Cast(Base& from) {
  DCHECK(Is<Derived>(from));
  return UncheckedCast<Derived&>(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived* Cast(Base* from) {
  return from ? &UncheckedCast<Derived>(*from) : nullptr;
}

// `CheckedCast<>()` performs a cast from `Base` to `Derived`. Type checks are
// implemented as CHECKs.
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived& CheckedCast(const Base& from) {
  CHECK(Is<Derived>(from));
  return UncheckedCast<const Derived&>(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived* CheckedCast(const Base* from) {
  return from ? &UncheckedCast<Derived>(*from) : nullptr;
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived& CheckedCast(Base& from) {
  CHECK(Is<Derived>(from));
  return UncheckedCast<Derived&>(from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived* CheckedCast(Base* from) {
  return from ? &UncheckedCast<Derived>(*from) : nullptr;
}

// `DynamicCast<>()` performs a cast from `Base` to `Derived` if the type checks
// succeed. Otherwise it returns nullptr.
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
const Derived* DynamicCast(const Base* from) {
  if (!from || !Is<Derived>(*from)) {
    return nullptr;
  }
  return &UncheckedCast<Derived>(*from);
}
template <typename Derived, typename Base>
  requires(!IsOnHeapV8Type<Base>)
Derived* DynamicCast(Base* from) {
  if (!from || !Is<Derived>(*from)) {
    return nullptr;
  }
  return &UncheckedCast<Derived>(*from);
}

}  // namespace v8::internal

#endif  // V8_UTILS_CASTING_H_
